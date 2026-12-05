#include "AssetStore.h"

#include "BackendClient.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTextStream>
#include <QUrl>

#include <memory>
#include <algorithm>

#include <assimp/Importer.hpp>
#include <assimp/material.h>
#include <assimp/scene.h>

namespace {
const QString kId = QStringLiteral("id");
const QString kName = QStringLiteral("name");
const QString kDescription = QStringLiteral("description");
const QString kCategory = QStringLiteral("category");
const QString kOwner = QStringLiteral("owner");
const QString kFile = QStringLiteral("file");
const QString kFileName = QStringLiteral("fileName");
const QString kTextures = QStringLiteral("textures");
const QString kRemote = QStringLiteral("remote");     // saved in the database
const QString kFiles = QStringLiteral("files");       // the database's file list
const QString kCharacterCategory = QStringLiteral("Character");

// A model's main file has one of these formats; everything else uploaded with it is a companion
const QSet<QString> kModelFormats { "gltf", "glb", "obj", "stl", "fbx", "dae", "ply", "3ds", "blend" };

BackendClient* backend() { return BackendClient::instance(); }

QString cacheDir(const QString& modelId)
{
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/models/") + modelId;
}

// A relative path that stays inside the model's folder, or "" if it doesn't
QString safeRelative(const QString& path)
{
    const QString clean = QDir::cleanPath(QString(path).replace(QLatin1Char('\\'), QLatin1Char('/')));
    if (clean.isEmpty() || clean == QLatin1String(".") || clean.startsWith(QLatin1String("../"))
        || clean == QLatin1String("..") || QDir::isAbsolutePath(clean))
        return {};
    return clean;
}

// Files a model file refers to (glTF buffers and images, OBJ materials and their maps)
QList<BackendClient::Upload> companionFiles(const QString& modelPath)
{
    QList<BackendClient::Upload> result;
    const QFileInfo info(modelPath);
    const QDir dir = info.dir();
    const QString extension = info.suffix().toLower();
    auto add = [&](const QString& reference, const QString& role) {
        const QString relative = safeRelative(reference);
        if (relative.isEmpty() || !QFileInfo(dir.filePath(relative)).isFile())
            return;
        for (const auto& existing : result)
            if (existing.name == relative)
                return;
        result.append({ dir.filePath(relative), relative, role });
    };

    if (extension == QLatin1String("gltf")) {
        QFile file(modelPath);
        if (!file.open(QIODevice::ReadOnly))
            return result;
        const QJsonObject gltf = QJsonDocument::fromJson(file.readAll()).object();
        const auto addUris = [&](const QString& key, const QString& role) {
            for (const QJsonValue& entry : gltf.value(key).toArray()) {
                const QString uri = entry.toObject().value(QStringLiteral("uri")).toString();
                if (!uri.isEmpty() && !uri.startsWith(QLatin1String("data:")))
                    add(QUrl::fromPercentEncoding(uri.toUtf8()), role);
            }
        };
        addUris(QStringLiteral("buffers"), QStringLiteral("geometry"));
        addUris(QStringLiteral("images"), QStringLiteral("material"));
    } else if (extension == QLatin1String("obj")) {
        QFile file(modelPath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            return result;
        QStringList materialFiles;
        QTextStream lines(&file);
        while (!lines.atEnd()) {
            const QString line = lines.readLine().trimmed();
            if (line.startsWith(QLatin1String("mtllib ")))
                materialFiles << line.mid(7).trimmed();
        }
        for (const QString& mtl : materialFiles) {
            add(mtl, QStringLiteral("material"));
            QFile material(dir.filePath(mtl));
            if (!material.open(QIODevice::ReadOnly | QIODevice::Text))
                continue;
            QTextStream mtlLines(&material);
            while (!mtlLines.atEnd()) {
                const QStringList parts = mtlLines.readLine().trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
                if (parts.size() < 2)
                    continue;
                const QString key = parts.first().toLower();
                if (key.startsWith(QLatin1String("map_")) || key == QLatin1String("bump")
                    || key == QLatin1String("disp") || key == QLatin1String("decal") || key == QLatin1String("norm"))
                    add(parts.last(), QStringLiteral("material"));
            }
        }
    } else if (extension == QLatin1String("fbx")) {
        // External textures (Blender's FBX export doesn't embed them by default). The path may
        // be relative or absolute (as Blender often writes it); either way the image is stored
        // next to the model, and the viewer looks there when the path doesn't work.
        Assimp::Importer importer;
        const aiScene* scene = importer.ReadFile(modelPath.toStdString(), 0);
        for (unsigned m = 0; scene && m < scene->mNumMaterials; m++) {
            for (int t = aiTextureType_DIFFUSE; t <= AI_TEXTURE_TYPE_MAX; t++) {
                for (unsigned i = 0; i < scene->mMaterials[m]->GetTextureCount(aiTextureType(t)); i++) {
                    aiString path;
                    if (scene->mMaterials[m]->GetTexture(aiTextureType(t), i, &path) != AI_SUCCESS)
                        continue;
                    const QString reference = QString::fromUtf8(path.C_Str());
                    if (reference.isEmpty() || reference.startsWith(QLatin1Char('*'))
                        || scene->GetEmbeddedTexture(path.C_Str()))
                        continue;   // embedded in the .fbx
                    const QString name = QFileInfo(QString(reference).replace(QLatin1Char('\\'), QLatin1Char('/'))).fileName();
                    QString found;
                    for (const QString& candidate : { QDir::isAbsolutePath(reference) ? reference : dir.filePath(reference),
                                                      dir.filePath(name) })
                        if (QFileInfo(candidate).isFile()) { found = candidate; break; }
                    const bool known = std::any_of(result.cbegin(), result.cend(),
                                                   [&](const BackendClient::Upload& u) { return u.name == name; });
                    if (!found.isEmpty() && !name.isEmpty() && !known)
                        result.append({ found, name, QStringLiteral("material") });
                }
            }
        }
    }
    return result;
}

// Everything to upload for a model: the model file, its companions and the chosen textures
QList<BackendClient::Upload> uploadList(const QVariantMap& entry)
{
    const QString modelPath = entry.value(kFile).toUrl().toLocalFile();
    QList<BackendClient::Upload> files { { modelPath, QFileInfo(modelPath).fileName(), QStringLiteral("geometry") } };
    files += companionFiles(modelPath);

    auto taken = [&files](const QString& name) {
        for (const auto& file : files)
            if (file.name.compare(name, Qt::CaseInsensitive) == 0)
                return true;
        return false;
    };
    for (const QVariant& value : entry.value(kTextures).toList()) {
        const QVariantMap texture = value.toMap();
        const QString path = texture.value(QStringLiteral("url")).toUrl().toLocalFile();
        if (path.isEmpty())
            continue;
        // The slot is saved in model_textures (texture_type); the image itself in model_files
        const bool specular = texture.value(QStringLiteral("type")).toString() == QLatin1String("specular");
        QString name = QFileInfo(path).fileName();
        while (taken(name))     // two files can't share a name inside one model
            name = (specular ? QStringLiteral("specular_") : QStringLiteral("basecolor_")) + name;
        files.append({ path, name, QStringLiteral("texture"),
                       specular ? QStringLiteral("specular") : QStringLiteral("diffuse") });
    }
    return files;
}

QString modelPathIn(const QString& dir, const QVariantList& files)
{
    for (const QVariant& value : files) {
        const QVariantMap file = value.toMap();
        if (file.value(QStringLiteral("file_role")).toString() == QLatin1String("geometry")
            && kModelFormats.contains(file.value(QStringLiteral("file_format")).toString().toLower()))
            return dir + QLatin1Char('/') + file.value(QStringLiteral("file_name")).toString();
    }
    return {};
}

bool allCached(const QString& dir, const QVariantList& files)
{
    for (const QVariant& value : files) {
        const QVariantMap file = value.toMap();
        const QFileInfo info(dir + QLatin1Char('/') + file.value(QStringLiteral("file_name")).toString());
        if (!info.isFile() || info.size() != file.value(QStringLiteral("file_size")).toLongLong())
            return false;
        // Replaced in the database after it was downloaded (e.g. by a collaborator)
        const QDateTime stored = QDateTime::fromString(file.value(QStringLiteral("created_on")).toString(), Qt::ISODateWithMs);
        if (stored.isValid() && info.lastModified() < stored)
            return false;
    }
    return !files.isEmpty();
}

// Points the entry at its cached files
void useCache(QVariantMap& entry)
{
    const QString dir = cacheDir(entry.value(kId).toString());
    const QVariantList files = entry.value(kFiles).toList();
    const QString modelPath = modelPathIn(dir, files);
    if (modelPath.isEmpty())
        return;
    QVariantList textures;
    for (const QVariant& value : files) {
        const QVariantMap file = value.toMap();
        if (file.value(QStringLiteral("file_role")).toString() != QLatin1String("texture"))
            continue;
        textures.append(QVariantMap {
            { QStringLiteral("type"), file.value(QStringLiteral("texture_slot")).toString() },
            { QStringLiteral("url"),
              QUrl::fromLocalFile(dir + QLatin1Char('/') + file.value(QStringLiteral("file_name")).toString()) },
        });
    }
    entry[kFile] = QUrl::fromLocalFile(modelPath);
    entry[kFileName] = QFileInfo(modelPath).fileName();
    entry[kTextures] = textures;
}
}

AssetStore::AssetStore(QObject* parent)
    : QObject(parent)
    , m_categories { QStringLiteral("Tops"), QStringLiteral("Bottoms"), QStringLiteral("Hats"),
                     QStringLiteral("Hair"), QStringLiteral("Shoes"), QStringLiteral("Accessories") }
    , m_defaultCategories { m_categories }
{
    connect(backend(), &BackendClient::onlineChanged, this, [this]() {
        const bool online = backend()->online();
        if (online && !m_wasOnline)
            loadFromServer();
        m_wasOnline = online;
    });
    if (backend()->online()) {
        m_wasOnline = true;
        loadFromServer();
    }
}

QString AssetStore::nextId(const QString& prefix)
{
    return prefix + QString::number(m_nextId++);
}

int AssetStore::itemIndex(const QString& id) const
{
    for (int i = 0; i < m_items.size(); i++)
        if (m_items[i].toMap().value(kId).toString() == id)
            return i;
    return -1;
}

int AssetStore::characterIndex(const QString& id) const
{
    for (int i = 0; i < m_characters.size(); i++)
        if (m_characters[i].toMap().value(kId).toString() == id)
            return i;
    return -1;
}

bool AssetStore::visibleToCurrent(const QVariantMap& item) const
{
    const QString owner = item.value(kOwner).toString();
    return owner.isEmpty() || owner == m_currentCharacterId;
}

QStringList AssetStore::wornIds() const
{
    QStringList ids;
    for (auto it = m_selected.cbegin(); it != m_selected.cend(); ++it)
        if (!it.value().isEmpty())
            ids << it.value().value(m_active.value(it.key()));
    return ids;
}

void AssetStore::notify(bool outfitTouched)
{
    if (outfitTouched) {
        // Database items are downloaded when they get into a carousel, so the arrows switch at once
        for (auto it = m_selected.cbegin(); it != m_selected.cend(); ++it)
            for (const QString& id : it.value().mid(0, visiblePerCategory()))
                prepareLocal(id);
    }
    ++m_revision;
    emit changed();
    if (outfitTouched)
        emit outfitChanged();
}

// ---- Adding ---------------------------------------------------------------

QString AssetStore::addCharacter(const QString& name, const QString& description,
                                 const QUrl& modelFile, const QVariantList& textures)
{
    const QString id = nextId(QStringLiteral("char-"));
    m_characters.append(QVariantMap {
        { kId, id },
        { kName, name.isEmpty() ? modelFile.fileName() : name },
        { kDescription, description },
        { kCategory, kCharacterCategory },
        { kFile, modelFile },
        { kFileName, modelFile.fileName() },
        { kTextures, textures },
        { kRemote, false },
    });
    notify(false);
    uploadNew(id);
    return id;
}

QString AssetStore::addItem(const QString& name, const QString& description, const QString& category,
                            const QString& owner, const QUrl& modelFile, const QVariantList& textures)
{
    const QString id = nextId(QStringLiteral("item-"));
    m_items.append(QVariantMap {
        { kId, id },
        { kName, name.isEmpty() ? modelFile.fileName() : name },
        { kDescription, description },
        { kCategory, category },
        { kOwner, owner },
        { kFile, modelFile },
        { kFileName, modelFile.fileName() },
        { kTextures, textures },
        { kRemote, false },
    });
    if (!m_categories.contains(category))
        m_categories.append(category);
    notify(false);
    uploadNew(id);
    return id;
}

void AssetStore::addCategory(const QString& name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || trimmed.compare(kCharacterCategory, Qt::CaseInsensitive) == 0
        || m_categories.contains(trimmed, Qt::CaseInsensitive))
        return;
    m_categories.append(trimmed);
    m_unsavedCategories.append(trimmed);
    notify(false);

    // Saved in the database (closet_categories), so the drawer is there next time
    enqueue([this, trimmed](Step next) {
        if (!backend()->online()) {
            emit syncMessage(tr("The backend is offline, so the \"%1\" drawer is only kept until the app closes.")
                                 .arg(trimmed), true);
            next();
            return;
        }
        backend()->sendJson("POST", QStringLiteral("/categories"),
                            QJsonObject { { QStringLiteral("name"), trimmed } },
                            [this, trimmed, next](bool ok, const QJsonDocument&, const QString& error) {
                                if (ok)
                                    m_unsavedCategories.removeAll(trimmed);
                                else
                                    emit syncMessage(tr("Couldn't save the \"%1\" drawer: %2").arg(trimmed, error), true);
                                next();
                            });
    });
}

bool AssetStore::isDefaultCategory(const QString& name) const
{
    return m_defaultCategories.contains(name, Qt::CaseInsensitive);
}

int AssetStore::categoryItemCount(const QString& name) const
{
    int count = 0;
    for (const QVariant& value : m_items)
        if (value.toMap().value(kCategory).toString().compare(name, Qt::CaseInsensitive) == 0)
            ++count;
    return count;
}

void AssetStore::removeCategory(const QString& name)
{
    const int index = m_categories.indexOf(name);
    if (index < 0)
        return;
    if (isDefaultCategory(name)) {
        emit syncMessage(tr("\"%1\" is a built-in drawer and can't be deleted.").arg(name), true);
        return;
    }
    if (const int count = categoryItemCount(name)) {
        emit syncMessage(tr("\"%1\" still has %n item(s): move or delete them first.", nullptr, count).arg(name), true);
        return;
    }
    m_categories.removeAt(index);
    m_unsavedCategories.removeAll(name);
    notify(false);

    enqueue([this, name, index](Step next) {
        if (!backend()->online()) {
            emit syncMessage(tr("The backend is offline, so \"%1\" will be back next time the app opens.").arg(name), true);
            next();
            return;
        }
        const QString path = QStringLiteral("/categories/") + QString::fromUtf8(QUrl::toPercentEncoding(name));
        backend()->sendJson("DELETE", path, {},
                            [this, name, index, next](bool ok, const QJsonDocument&, const QString& error) {
                                if (!ok) {
                                    if (!m_categories.contains(name, Qt::CaseInsensitive)) {
                                        m_categories.insert(qMin(index, m_categories.size()), name);
                                        notify(false);
                                    }
                                    emit syncMessage(tr("Couldn't delete the \"%1\" drawer: %2").arg(name, error), true);
                                }
                                next();
                            });
    });
}

// ---- Editing / deleting ---------------------------------------------------

void AssetStore::updateItem(const QString& id, const QString& name, const QString& description,
                            const QString& category, const QString& owner)
{
    const int index = itemIndex(id);
    if (index < 0)
        return;
    QVariantMap item = m_items[index].toMap();
    if (!name.trimmed().isEmpty())
        item[kName] = name.trimmed();
    item[kDescription] = description;
    item[kCategory] = category;
    item[kOwner] = owner;
    m_items[index] = item;
    if (!m_categories.contains(category))
        m_categories.append(category);

    // Moved to another category or to another character: take it off
    pruneSelection();
    notify(true);
    pushChanges(id);
}

void AssetStore::removeItem(const QString& id)
{
    const int index = itemIndex(id);
    if (index < 0)
        return;
    deselect(id);
    m_items.removeAt(index);
    notify(true);
    deleteRemote(id);
}

void AssetStore::updateCharacter(const QString& id, const QString& name, const QString& description)
{
    const int index = characterIndex(id);
    if (index < 0)
        return;
    QVariantMap character = m_characters[index].toMap();
    if (!name.trimmed().isEmpty())
        character[kName] = name.trimmed();
    character[kDescription] = description;
    m_characters[index] = character;
    if (id == m_currentCharacterId)
        emit currentCharacterChanged();
    notify(false);
    pushChanges(id);
}

void AssetStore::removeCharacter(const QString& id)
{
    const int index = characterIndex(id);
    if (index < 0)
        return;
    m_characters.removeAt(index);
    for (QVariant& entry : m_items) {
        QVariantMap item = entry.toMap();
        if (item.value(kOwner).toString() == id) {
            item[kOwner] = QString();
            entry = item;
        }
    }
    if (id == m_currentCharacterId) {
        m_currentCharacterId.clear();
        emit currentCharacterChanged();
        emit loadCharacterRequested(QUrl(), {});
    }
    notify(false);
    // The database moves the items to All too (parent_charModel is ON DELETE SET NULL)
    deleteRemote(id);
}

int AssetStore::ownedItemCount(const QString& characterId) const
{
    int count = 0;
    for (const QVariant& entry : m_items)
        if (entry.toMap().value(kOwner).toString() == characterId)
            ++count;
    return count;
}

// ---- Looking up -----------------------------------------------------------

QVariantList AssetStore::itemsFor(const QString& category) const
{
    QVariantList result;
    for (const QVariant& entry : m_items) {
        QVariantMap item = entry.toMap();
        if (item.value(kCategory).toString() != category || !visibleToCurrent(item))
            continue;
        const QString owner = item.value(kOwner).toString();
        item.insert(QStringLiteral("ownerName"),
                    owner.isEmpty() ? QStringLiteral("All") : character(owner).value(kName).toString());
        result.append(item);
    }
    return result;
}

QVariantMap AssetStore::character(const QString& id) const
{
    const int index = characterIndex(id);
    return index < 0 ? QVariantMap() : m_characters[index].toMap();
}

QVariantMap AssetStore::item(const QString& id) const
{
    const int index = itemIndex(id);
    return index < 0 ? QVariantMap() : m_items[index].toMap();
}

QVariantMap AssetStore::entry(const QString& id) const
{
    const QVariantMap found = item(id);
    return found.isEmpty() ? character(id) : found;
}

void AssetStore::setCurrentCharacterId(const QString& id)
{
    if (id == m_currentCharacterId)
        return;
    m_currentCharacterId = id;
    // The previous character's clothes come off; items for All stay on
    pruneSelection();
    emit currentCharacterChanged();
    notify(true);

    if (id.isEmpty()) {
        emit loadCharacterRequested(QUrl(), {});
    } else if (prepareLocal(id)) {
        const QVariantMap current = character(id);
        emit loadCharacterRequested(current.value(kFile).toUrl(), current.value(kTextures).toList());
    }
    // otherwise it loads when the download finishes
}

// ---- Outfit ---------------------------------------------------------------

int AssetStore::toggleSelected(const QString& itemId)
{
    const QVariantMap item = this->item(itemId);
    if (item.isEmpty())
        return 0;
    const QString category = item.value(kCategory).toString();
    QStringList& selected = m_selected[category];

    if (selected.contains(itemId)) {
        deselect(itemId);
        notify(true);
        return 0;
    }
    selected.append(itemId);
    if (selected.size() > visiblePerCategory()) {
        // Waits in line until one of the showing ones is taken off
        notify(true);
        return 2;
    }
    // The newest pick is the one worn
    m_active[category] = selected.size() - 1;
    notify(true);
    return 1;
}

void AssetStore::deselect(const QString& itemId)
{
    for (auto it = m_selected.begin(); it != m_selected.end(); ++it) {
        QStringList& list = it.value();
        const int index = list.indexOf(itemId);
        if (index < 0)
            continue;
        list.removeAt(index);
        // Taking off the worn one keeps the same place, so the next in line moves into it
        int& active = m_active[it.key()];
        if (index < active || active >= qMin(list.size(), visiblePerCategory()))
            active = qMax(0, active - 1);
    }
}

void AssetStore::pruneSelection()
{
    for (auto it = m_selected.begin(); it != m_selected.end(); ++it) {
        const QStringList ids = it.value();
        for (const QString& id : ids) {
            const QVariantMap item = this->item(id);
            if (item.isEmpty() || item.value(kCategory).toString() != it.key() || !visibleToCurrent(item))
                deselect(id);
        }
    }
}

int AssetStore::selectionNumber(const QString& itemId) const
{
    for (auto it = m_selected.cbegin(); it != m_selected.cend(); ++it) {
        const int index = it.value().indexOf(itemId);
        if (index >= 0)
            return index + 1;
    }
    return 0;
}

bool AssetStore::isWorn(const QString& itemId) const
{
    for (auto it = m_selected.cbegin(); it != m_selected.cend(); ++it) {
        const int index = it.value().indexOf(itemId);
        if (index >= 0)
            return index == m_active.value(it.key());
    }
    return false;
}

int AssetStore::selectedCount(const QString& category) const
{
    return m_selected.value(category).size();
}

int AssetStore::showingCount(const QString& category) const
{
    return qMin(selectedCount(category), visiblePerCategory());
}

int AssetStore::activeNumber(const QString& category) const
{
    return m_selected.value(category).isEmpty() ? 0 : m_active.value(category) + 1;
}

void AssetStore::cycle(const QString& category, int step)
{
    const int count = showingCount(category);
    if (count < 2)
        return;
    int& active = m_active[category];
    active = ((active + step) % count + count) % count;
    notify(true);
}

void AssetStore::removeWorn(const QString& category)
{
    const QStringList list = m_selected.value(category);
    if (list.isEmpty())
        return;
    deselect(list.value(m_active.value(category)));
    notify(true);
}

QStringList AssetStore::selectedIds() const
{
    QStringList ids;
    for (auto it = m_selected.cbegin(); it != m_selected.cend(); ++it)
        ids += it.value();
    return ids;
}

int AssetStore::applyAgentResult(const QString& action, const QStringList& ids)
{
    int changedCount = 0;
    const bool show = action == QLatin1String("show");
    if (show || action == QLatin1String("add") || action == QLatin1String("select")) {
        if (show) {
            // "show me all green tops": the matches replace what was selected in their categories
            QSet<QString> categories;
            for (const QString& id : ids) {
                const QVariantMap item = this->item(id);
                if (!item.isEmpty() && visibleToCurrent(item))
                    categories.insert(item.value(kCategory).toString());
            }
            for (const QString& category : categories) {
                changedCount += m_selected.value(category).size();
                m_selected[category].clear();
                m_active[category] = 0;
            }
        }
        QSet<QString> wornFirst;
        for (const QString& id : ids) {
            const QVariantMap item = this->item(id);
            if (item.isEmpty() || !visibleToCurrent(item))
                continue;
            const QString category = item.value(kCategory).toString();
            QStringList& list = m_selected[category];
            if (list.contains(id))
                continue;
            list.append(id);
            ++changedCount;
            // The first match of each category is put on, if it made it into the carousel
            if (!wornFirst.contains(category) && list.size() <= visiblePerCategory()) {
                wornFirst.insert(category);
                m_active[category] = list.size() - 1;
            }
        }
    } else if (action == QLatin1String("remove") || action == QLatin1String("deselect")) {
        for (const QString& id : ids) {
            if (selectionNumber(id) > 0) {
                deselect(id);
                ++changedCount;
            }
        }
    }
    if (changedCount > 0)
        notify(true);
    return changedCount;
}

QVariantList AssetStore::outfit() const
{
    QVariantList result;
    // Category order keeps the list stable
    for (const QString& category : m_categories) {
        const QStringList ids = m_selected.value(category);
        if (ids.isEmpty())
            continue;
        const QVariantMap item = this->item(ids.value(m_active.value(category)));
        // Not downloaded yet: shows once it is
        if (item.isEmpty() || !item.value(kFile).toUrl().isValid())
            continue;
        // Changes when the item's files are replaced, so the viewport loads the new ones
        QStringList fileIds;
        for (const QVariant& file : item.value(kFiles).toList())
            fileIds << file.toMap().value(QStringLiteral("file_id")).toString();
        result.append(QVariantMap {
            { kId, item.value(kId) },
            { QStringLiteral("version"), fileIds.join(QLatin1Char(',')) },
            { kCategory, category },
            { kName, item.value(kName) },
            { kFile, item.value(kFile) },
            { kTextures, item.value(kTextures) },
        });
    }
    return result;
}

// ---- Backend: loading -----------------------------------------------------

QVariantMap AssetStore::fromServer(const QVariantMap& model) const
{
    const QString id = model.value(QStringLiteral("model_id")).toString();
    QVariantMap entry {
        { kId, id },
        { kName, model.value(QStringLiteral("model_name")).toString() },
        { kDescription, model.value(QStringLiteral("description")).toString() },
        { kCategory, model.value(QStringLiteral("category")).toString() },
        { kOwner, model.value(QStringLiteral("parent_character_id")).toString() },
        { kFile, QUrl() },
        { kFileName, QString() },
        { kTextures, QVariantList() },
        { kRemote, true },
        { kFiles, model.value(QStringLiteral("files")).toList() },
    };
    // Already downloaded on an earlier run?
    if (allCached(cacheDir(id), entry.value(kFiles).toList()))
        useCache(entry);
    return entry;
}

void AssetStore::refresh()
{
    if (!backend()->online()) {
        // Coming back online loads everything (see the constructor)
        emit syncMessage(tr("The backend is offline: trying to reconnect…"), true);
        backend()->reconnect();
        return;
    }
    m_announceRefresh = true;
    loadFromServer();
}

void AssetStore::loadFromServer()
{
    // The closet drawers, in order (including empty ones such as a new "Weapons")
    backend()->getJson(QStringLiteral("/categories"), [this](bool ok, const QJsonDocument& body, const QString&) {
        if (!ok)
            return;
        QStringList categories, defaults;
        for (const QJsonValue& value : body.array()) {
            // [{ name, is_default }]
            const QString name = value.toObject().value(QStringLiteral("name")).toString();
            if (name.isEmpty())
                continue;
            categories << name;
            if (value.toObject().value(QStringLiteral("is_default")).toBool())
                defaults << name;
        }
        m_defaultCategories = defaults;
        // plus drawers added here that aren't saved yet, and any an item is in. A drawer
        // someone else deleted goes away.
        QStringList extra = m_unsavedCategories;
        for (const QVariant& value : std::as_const(m_items))
            extra << value.toMap().value(kCategory).toString();
        for (const QString& category : std::as_const(extra))
            if (!category.isEmpty() && !categories.contains(category, Qt::CaseInsensitive))
                categories << category;
        if (categories != m_categories) {
            m_categories = categories;
            notify(false);
        }
    });

    backend()->getJson(QStringLiteral("/models"), [this](bool ok, const QJsonDocument& body, const QString& error) {
        if (!ok) {
            m_announceRefresh = false;
            emit syncMessage(tr("Couldn't load the closet from the database: %1").arg(error), true);
            return;
        }
        const QVariantMap oldCharacter = character(m_currentCharacterId);
        QVariantList characters, items;
        for (const QJsonValue& value : body.array()) {
            QVariantMap entry = fromServer(value.toObject().toVariantMap());
            // Keep the local file of things uploaded during this session, unless someone has
            // changed the model's files since (then the new ones are downloaded)
            const QVariantMap known = this->entry(entry.value(kId).toString());
            if (!entry.value(kFile).toUrl().isValid() && known.value(kFile).toUrl().isValid()
                && (!known.value(kRemote).toBool() || known.value(kFiles) == entry.value(kFiles))) {
                entry[kFile] = known.value(kFile);
                entry[kFileName] = known.value(kFileName);
                entry[kTextures] = known.value(kTextures);
            }
            if (entry.value(kCategory).toString() == kCharacterCategory) {
                characters.append(entry);
            } else {
                items.append(entry);
                const QString category = entry.value(kCategory).toString();
                if (!m_categories.contains(category))
                    m_categories.append(category);
            }
        }
        // Keep what was added while the backend was offline (not uploaded yet)
        for (const QVariant& value : std::as_const(m_characters))
            if (!value.toMap().value(kRemote).toBool())
                characters.append(value);
        for (const QVariant& value : std::as_const(m_items))
            if (!value.toMap().value(kRemote).toBool())
                items.append(value);
        m_characters = characters;
        m_items = items;

        if (!m_currentCharacterId.isEmpty() && characterIndex(m_currentCharacterId) < 0) {
            m_currentCharacterId.clear();
            emit loadCharacterRequested(QUrl(), {});
        } else if (!m_currentCharacterId.isEmpty()) {
            // Its files changed: show the new version (now, or once it is downloaded)
            const QVariantMap current = character(m_currentCharacterId);
            if (current.value(kFiles) != oldCharacter.value(kFiles)
                || current.value(kFile) != oldCharacter.value(kFile)) {
                if (current.value(kFile).toUrl().isValid())
                    emit loadCharacterRequested(current.value(kFile).toUrl(), current.value(kTextures).toList());
                else
                    prepareLocal(m_currentCharacterId);
            }
        }
        pruneSelection();
        emit currentCharacterChanged();
        notify(true);
        if (m_announceRefresh) {
            m_announceRefresh = false;
            emit syncMessage(tr("Up to date"), false);
        }
    });
}

bool AssetStore::updateEntry(const QString& id, const std::function<void(QVariantMap&)>& change)
{
    for (QVariantList* list : { &m_characters, &m_items }) {
        for (QVariant& value : *list) {
            QVariantMap entry = value.toMap();
            if (entry.value(kId).toString() != id)
                continue;
            change(entry);
            value = entry;
            return true;
        }
    }
    return false;
}

bool AssetStore::prepareLocal(const QString& id)
{
    const QVariantMap found = entry(id);
    if (found.isEmpty())
        return false;
    if (found.value(kFile).toUrl().isValid())
        return true;
    if (!found.value(kRemote).toBool() || m_downloading.contains(id))
        return false;

    const QString dir = cacheDir(id);
    const QVariantList files = found.value(kFiles).toList();
    if (allCached(dir, files)) {
        updateEntry(id, useCache);
        return true;
    }
    if (files.isEmpty() || modelPathIn(dir, files).isEmpty()) {
        emit syncMessage(tr("\"%1\" has no model file in the database.").arg(found.value(kName).toString()), true);
        return false;
    }

    m_downloading.insert(id);
    auto remaining = std::make_shared<int>(files.size());
    auto failure = std::make_shared<QString>();
    for (const QVariant& value : files) {
        const QVariantMap file = value.toMap();
        const QString relative = safeRelative(file.value(QStringLiteral("file_name")).toString());
        if (relative.isEmpty()) {
            if (--*remaining == 0) {
                m_downloading.remove(id);
                downloaded(id);
            }
            continue;
        }
        backend()->download(QStringLiteral("/files/") + file.value(QStringLiteral("file_id")).toString(),
                            dir + QLatin1Char('/') + relative,
                            [this, id, remaining, failure](bool ok, const QString& error) {
                                if (!ok && failure->isEmpty())
                                    *failure = error;
                                if (--*remaining > 0)
                                    return;
                                m_downloading.remove(id);
                                if (!failure->isEmpty()) {
                                    emit syncMessage(tr("Couldn't download \"%1\": %2")
                                                         .arg(entry(id).value(kName).toString(), *failure), true);
                                    return;
                                }
                                downloaded(id);
                            });
    }
    return false;
}

void AssetStore::downloaded(const QString& id)
{
    updateEntry(id, useCache);
    notify(true);
    if (id == m_currentCharacterId) {
        const QVariantMap current = character(id);
        emit loadCharacterRequested(current.value(kFile).toUrl(), current.value(kTextures).toList());
    }
}

// ---- Backend: saving (one request after another, in order) ----------------

void AssetStore::enqueue(std::function<void(Step next)> operation)
{
    m_queue.append(std::move(operation));
    runQueue();
}

void AssetStore::runQueue()
{
    if (m_queueBusy || m_queue.isEmpty())
        return;
    m_queueBusy = true;
    auto operation = m_queue.takeFirst();
    operation([this]() {
        m_queueBusy = false;
        runQueue();
    });
}

QString AssetStore::resolve(const QString& id) const
{
    QString current = id;
    while (m_renamed.contains(current))
        current = m_renamed.value(current);
    return current;
}

void AssetStore::rename(const QString& oldId, const QString& newId)
{
    m_renamed.insert(oldId, newId);
    updateEntry(oldId, [&newId](QVariantMap& entry) { entry[kId] = newId; });
    for (QVariant& value : m_items) {
        QVariantMap item = value.toMap();
        if (item.value(kOwner).toString() == oldId) {
            item[kOwner] = newId;
            value = item;
        }
    }
    for (QStringList& list : m_selected)
        for (QString& selectedId : list)
            if (selectedId == oldId)
                selectedId = newId;
    if (m_currentCharacterId == oldId) {
        m_currentCharacterId = newId;
        emit currentCharacterChanged();
    }
    notify(true);
}

void AssetStore::uploadNew(const QString& localId)
{
    enqueue([this, localId](Step next) {
        const QVariantMap found = entry(localId);
        if (found.isEmpty()) {          // deleted before it was saved
            next();
            return;
        }
        const QString name = found.value(kName).toString();
        if (!backend()->online()) {
            emit syncMessage(tr("The backend is offline, so \"%1\" is only kept until the app closes.").arg(name), true);
            next();
            return;
        }
        const QString owner = resolve(found.value(kOwner).toString());
        const QJsonObject body {
            { QStringLiteral("model_name"), name.left(100) },
            { QStringLiteral("description"), found.value(kDescription).toString() },
            { QStringLiteral("category"), found.value(kCategory).toString() },
            { QStringLiteral("parent_character_id"),
              BackendClient::isDatabaseId(owner) ? QJsonValue(owner) : QJsonValue() },
        };
        backend()->sendJson("POST", QStringLiteral("/models"), body,
                            [this, localId, name, next](bool ok, const QJsonDocument& created, const QString& error) {
            if (!ok) {
                emit syncMessage(tr("Couldn't save \"%1\" to the database: %2").arg(name, error), true);
                next();
                return;
            }
            const QString modelId = created.object().value(QStringLiteral("model_id")).toString();
            const QVariantMap current = entry(localId);
            if (current.isEmpty()) {   // deleted meanwhile: its queued delete removes it
                m_renamed.insert(localId, modelId);
                next();
                return;
            }
            backend()->uploadFiles(QStringLiteral("/models/%1/files").arg(modelId), uploadList(current),
                                   [this, localId, modelId, name, next](bool ok, const QJsonDocument& files,
                                                                         const QString& error) {
                if (!ok) {
                    emit syncMessage(tr("Couldn't upload the files of \"%1\": %2").arg(name, error), true);
                    // Don't leave a model without files behind
                    backend()->sendJson("DELETE", QStringLiteral("/models/") + modelId, {},
                                        [](bool, const QJsonDocument&, const QString&) {});
                    next();
                    return;
                }
                // Copy what was uploaded into the cache: from now on the app uses the database's
                // copy, so moving or deleting the original file changes nothing
                const QVariantMap uploaded = entry(localId);
                const QString cache = cacheDir(modelId);
                for (const BackendClient::Upload& file : uploadList(uploaded)) {
                    const QString target = cache + QLatin1Char('/') + file.name;
                    QDir().mkpath(QFileInfo(target).absolutePath());
                    QFile::remove(target);
                    QFile::copy(file.path, target);
                }
                const QVariantList fileList = files.toVariant().toList();
                updateEntry(localId, [&fileList, &modelId, &localId](QVariantMap& entry) {
                    entry[kRemote] = true;
                    entry[kFiles] = fileList;
                    entry[kId] = modelId;           // useCache finds the folder by id
                    if (allCached(cacheDir(modelId), fileList))
                        useCache(entry);
                    entry[kId] = localId;           // rename() below switches every reference
                });
                rename(localId, modelId);
                next();
            });
        });
    });
}

void AssetStore::pushChanges(const QString& id)
{
    enqueue([this, id](Step next) {
        const QString remoteId = resolve(id);
        const QVariantMap found = entry(remoteId);
        if (found.isEmpty() || !BackendClient::isDatabaseId(remoteId) || !backend()->online()) {
            next();
            return;
        }
        QJsonObject body {
            { QStringLiteral("model_name"), found.value(kName).toString().left(100) },
            { QStringLiteral("description"), found.value(kDescription).toString() },
        };
        if (found.value(kCategory).toString() != kCharacterCategory) {
            const QString owner = resolve(found.value(kOwner).toString());
            body.insert(QStringLiteral("category"), found.value(kCategory).toString());
            body.insert(QStringLiteral("parent_character_id"),
                        BackendClient::isDatabaseId(owner) ? QJsonValue(owner) : QJsonValue());
        }
        backend()->sendJson("PATCH", QStringLiteral("/models/") + remoteId, body,
                            [this, next](bool ok, const QJsonDocument&, const QString& error) {
                                if (!ok)
                                    emit syncMessage(tr("Couldn't save the change: %1").arg(error), true);
                                next();
                            });
    });
}

void AssetStore::deleteRemote(const QString& id)
{
    enqueue([this, id](Step next) {
        const QString remoteId = resolve(id);
        if (!BackendClient::isDatabaseId(remoteId) || !backend()->online()) {
            next();
            return;
        }
        backend()->sendJson("DELETE", QStringLiteral("/models/") + remoteId, {},
                            [this, remoteId, next](bool ok, const QJsonDocument&, const QString& error) {
                                if (ok)
                                    QDir(cacheDir(remoteId)).removeRecursively();
                                else
                                    emit syncMessage(tr("Couldn't delete it from the database: %1").arg(error), true);
                                next();
                            });
    });
}
