#include "ModelExporter.h"

#include <QFileInfo>
#include <QImage>
#include <QPointer>

#include <assimp/Exporter.hpp>
#include <assimp/Importer.hpp>
#include <assimp/SceneCombiner.h>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

namespace {

struct Part
{
    std::string name;
    std::string path;
    std::vector<std::pair<std::string, std::string>> textures;   // (diffuse | specular, path)
};

struct Format
{
    const char* id;
    const char* name;
    const char* extension;
};

const Format kFormats[] = {
    { "glb2", "GLB (binary glTF)", "glb" },
    { "gltf2", "glTF", "gltf" },
    { "obj", "OBJ", "obj" },
    { "fbx", "FBX", "fbx" },
    { "stlb", "STL", "stl" },
    { "ply", "PLY", "ply" },
    { "collada", "Collada (DAE)", "dae" },
    { "3mf", "3MF", "3mf" },
};

void setTexture(aiMaterial* material, aiTextureType type, unsigned index, const std::string& path)
{
    aiString value(path);
    material->AddProperty(&value, AI_MATKEY_TEXTURE(type, index));
}

// Writes the scene's embedded textures to files, so every texture is a file path from here on
std::vector<std::string> extractEmbedded(aiScene* scene, const fs::path& folder, const std::string& prefix)
{
    std::vector<std::string> files;
    for (unsigned i = 0; i < scene->mNumTextures; i++) {
        const aiTexture* texture = scene->mTextures[i];
        std::string extension = texture->mHeight == 0 && texture->achFormatHint[0] ? texture->achFormatHint : "png";
        const fs::path file = folder / (prefix + "_texture" + std::to_string(i) + "." + extension);
        if (texture->mHeight == 0) {
            std::ofstream out(file, std::ios::binary);
            out.write(reinterpret_cast<const char*>(texture->pcData), texture->mWidth);
        } else {
            // raw BGRA texels: the same byte order as QImage::Format_ARGB32
            QImage image(reinterpret_cast<const uchar*>(texture->pcData), int(texture->mWidth),
                         int(texture->mHeight), QImage::Format_ARGB32);
            image.save(QString::fromStdString(file.string()));
        }
        files.push_back(file.string());
    }
    return files;
}

// FBX files give their unit (UnitScaleFactor = centimetres per unit); the scale to metres
float fbxToMetres(const aiScene* scene, const fs::path& file)
{
    std::string ext = file.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    if (ext != ".fbx" || !scene->mMetaData)
        return 1.0f;
    double factor = 0.0;
    float factorF = 0.0f;
    if (scene->mMetaData->Get("UnitScaleFactor", factor) && factor > 0.0)
        return float(factor / 100.0);
    if (scene->mMetaData->Get("UnitScaleFactor", factorF) && factorF > 0.0f)
        return factorF / 100.0f;
    return 1.0f;
}

// STL / PLY / 3MF are Z-up (see Model.cpp); the app works Y-up
bool isZUp(const std::string& extensionOrFormat)
{
    std::string e = extensionOrFormat;
    std::transform(e.begin(), e.end(), e.begin(), ::tolower);
    return e == ".stl" || e == ".ply" || e == ".3mf" || e == "stlb" || e == "stl" || e == "ply" || e == "3mf";
}

// Positions get the whole matrix, normals only its rotation
void transformMeshes(aiScene* scene, const aiMatrix4x4& matrix)
{
    const aiMatrix3x3 rotation(matrix);
    for (unsigned m = 0; m < scene->mNumMeshes; m++) {
        aiMesh* mesh = scene->mMeshes[m];
        for (unsigned v = 0; v < mesh->mNumVertices; v++) {
            mesh->mVertices[v] = matrix * mesh->mVertices[v];
            if (mesh->HasNormals())
                mesh->mNormals[v] = (rotation * mesh->mNormals[v]).Normalize();
        }
    }
}

// (x, y, z) -> (x, z, -y): Z-up file -> Y-up app. Its inverse goes the other way.
aiMatrix4x4 zUpToYUp()
{
    return aiMatrix4x4(1, 0, 0, 0,
                       0, 0, 1, 0,
                       0, -1, 0, 0,
                       0, 0, 0, 1);
}

std::string runExport(const std::vector<Part>& parts, const std::string& format, const fs::path& outPath,
                      std::string& warnings)
{
    std::mt19937 random(std::random_device {}());
    const fs::path temp = fs::temp_directory_path() / ("assetlibrary-export-" + std::to_string(random()));
    fs::create_directories(temp);
    struct Cleanup { fs::path dir; ~Cleanup() { std::error_code e; fs::remove_all(dir, e); } } cleanup { temp };

    std::vector<aiScene*> scenes;
    for (size_t p = 0; p < parts.size(); p++) {
        const Part& part = parts[p];
        Assimp::Importer importer;
        // PreTransformVertices bakes node offsets into the vertices: FBX / 3MF / PLY / STL
        // exporters lose or ignore node transforms, and the clothes must stay in place
        if (!importer.ReadFile(part.path, aiProcess_Triangulate | aiProcess_SortByPType
                                              | aiProcess_PreTransformVertices)) {
            for (aiScene* scene : scenes)
                delete scene;
            return "Could not read " + part.path + ": " + importer.GetErrorString();
        }
        aiScene* scene = importer.GetOrphanedScene();
        // Into the app's space, like the viewer (Model.cpp): FBX centimetres -> metres,
        // Z-up STL / PLY / 3MF -> Y-up
        if (const float toMetres = fbxToMetres(scene, part.path); toMetres != 1.0f) {
            aiMatrix4x4 scale;
            aiMatrix4x4::Scaling(aiVector3D(toMetres), scale);
            transformMeshes(scene, scale);
        }
        if (isZUp(fs::path(part.path).extension().string()))
            transformMeshes(scene, zUpToYUp());
        const fs::path base = fs::path(part.path).parent_path();
        const std::vector<std::string> embedded = extractEmbedded(scene, temp, "part" + std::to_string(p));

        // Every texture becomes an absolute path (embedded ones point at the extracted files)
        for (unsigned m = 0; m < scene->mNumMaterials; m++) {
            aiMaterial* material = scene->mMaterials[m];
            for (int t = aiTextureType_DIFFUSE; t <= AI_TEXTURE_TYPE_MAX; t++) {
                const auto type = aiTextureType(t);
                for (unsigned i = 0; i < material->GetTextureCount(type); i++) {
                    aiString path;
                    if (material->GetTexture(type, i, &path) != AI_SUCCESS)
                        continue;
                    std::string resolved = path.C_Str();
                    if (!resolved.empty() && resolved[0] == '*') {
                        const size_t n = std::strtoul(resolved.c_str() + 1, nullptr, 10);
                        resolved = n < embedded.size() ? embedded[n] : std::string();
                    } else if (const aiTexture* texture = scene->GetEmbeddedTexture(resolved.c_str())) {
                        // embedded, referenced by file name (glTF / FBX)
                        for (unsigned k = 0; k < scene->mNumTextures; k++)
                            if (scene->mTextures[k] == texture)
                                resolved = embedded[k];
                    } else if (fs::path(resolved).is_relative()) {
                        resolved = (base / resolved).lexically_normal().string();
                    }
                    if (!resolved.empty())
                        setTexture(material, type, i, resolved);
                }
            }
            // Textures picked in Upload Model go on every material of the model
            for (const auto& [slot, file] : part.textures) {
                if (slot == "specular") {
                    setTexture(material, aiTextureType_SPECULAR, 0, file);
                } else {
                    setTexture(material, aiTextureType_DIFFUSE, 0, file);
                    setTexture(material, aiTextureType_BASE_COLOR, 0, file);
                }
            }
        }
        for (unsigned i = 0; i < scene->mNumTextures; i++)
            delete scene->mTextures[i];
        delete[] scene->mTextures;
        scene->mTextures = nullptr;
        scene->mNumTextures = 0;

        // One object per model, named after it (what Blender etc. show). Meshes go on a child
        // node: some exporters (3MF) skip meshes that hang on the root node itself.
        aiNode* root = scene->mRootNode;
        if (root->mNumMeshes > 0) {
            auto* object = new aiNode(part.name);
            object->mNumMeshes = root->mNumMeshes;
            object->mMeshes = root->mMeshes;
            root->mMeshes = nullptr;
            root->mNumMeshes = 0;
            root->addChildren(1, &object);
        }
        root->mName = aiString(part.name + "_root");
        scenes.push_back(scene);
    }

    aiScene* merged = nullptr;
    if (scenes.size() == 1) {
        merged = scenes.front();
    } else {
        // Each model under its own node, coordinates unchanged (deletes the inputs)
        Assimp::SceneCombiner::MergeScenes(&merged, scenes,
                                           AI_INT_MERGE_SCENE_GEN_UNIQUE_NAMES_IF_NECESSARY
                                               | AI_INT_MERGE_SCENE_GEN_UNIQUE_MATNAMES);
    }
    struct SceneOwner { aiScene* scene; ~SceneOwner() { delete scene; } } owner { merged };

    // Textures in the output: inside the file for glTF, next to it for everything else
    const bool embed = format == "glb2" || format == "gltf2";
    const fs::path outDir = outPath.parent_path();
    std::map<std::string, std::string> written;      // source path -> reference in the file
    std::vector<std::string> embeddedFiles;
    for (unsigned m = 0; m < merged->mNumMaterials; m++) {
        aiMaterial* material = merged->mMaterials[m];
        for (int t = aiTextureType_DIFFUSE; t <= AI_TEXTURE_TYPE_MAX; t++) {
            const auto type = aiTextureType(t);
            for (unsigned i = 0; i < material->GetTextureCount(type); i++) {
                aiString path;
                if (material->GetTexture(type, i, &path) != AI_SUCCESS || path.length == 0)
                    continue;
                const std::string source = path.C_Str();
                auto found = written.find(source);
                if (found == written.end()) {
                    std::string reference = fs::path(source).filename().string();
                    if (!fs::exists(source)) {
                        warnings += "Missing texture " + reference + ". ";
                    } else if (embed) {
                        reference = "*" + std::to_string(embeddedFiles.size());
                        embeddedFiles.push_back(source);
                    } else {
                        // avoid two different textures with the same name
                        std::string name = reference;
                        for (int n = 2; std::any_of(written.begin(), written.end(),
                                                    [&](const auto& w) { return w.second == name; }); n++)
                            name = std::to_string(n) + "_" + reference;
                        reference = name;
                        std::error_code error;
                        fs::copy_file(source, outDir / reference, fs::copy_options::overwrite_existing, error);
                        if (error)
                            warnings += "Couldn't copy texture " + reference + ". ";
                    }
                    found = written.emplace(source, reference).first;
                }
                setTexture(material, type, i, found->second);
            }
        }
    }
    if (!embeddedFiles.empty()) {
        merged->mNumTextures = unsigned(embeddedFiles.size());
        merged->mTextures = new aiTexture*[merged->mNumTextures];
        for (size_t i = 0; i < embeddedFiles.size(); i++) {
            std::ifstream in(embeddedFiles[i], std::ios::binary);
            const std::vector<char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            auto* texture = new aiTexture();
            texture->mWidth = unsigned(bytes.size());     // compressed (png / jpg) data
            texture->mHeight = 0;
            texture->pcData = new aiTexel[(bytes.size() + sizeof(aiTexel) - 1) / sizeof(aiTexel)];
            std::memcpy(texture->pcData, bytes.data(), bytes.size());
            std::string extension = fs::path(embeddedFiles[i]).extension().string();
            if (!extension.empty())
                extension.erase(0, 1);
            std::strncpy(texture->achFormatHint, extension == "jpeg" ? "jpg" : extension.c_str(), HINTMAXTEXTURELEN - 1);
            texture->mFilename = aiString(fs::path(embeddedFiles[i]).filename().string());
            merged->mTextures[i] = texture;
        }
    }

    // Out of the app's space, so the file opens the right way in Blender and other tools:
    // Assimp writes FBX in centimetres (UnitScaleFactor 1), STL / PLY / 3MF are Z-up
    if (format == "fbx") {
        aiMatrix4x4 scale;
        aiMatrix4x4::Scaling(aiVector3D(100.0f), scale);
        transformMeshes(merged, scale);
    } else if (isZUp(format)) {
        transformMeshes(merged, zUpToYUp().Inverse());
    }

    Assimp::Exporter exporter;
    if (exporter.Export(merged, format, outPath.string()) != AI_SUCCESS)
        return std::string("Export failed: ") + exporter.GetErrorString();
    return {};
}

}   // namespace

ModelExporter::ModelExporter(QObject* parent)
    : QObject(parent)
{
}

QVariantList ModelExporter::formats() const
{
    QVariantList list;
    for (const Format& format : kFormats)
        list.append(QVariantMap {
            { QStringLiteral("id"), QString::fromLatin1(format.id) },
            { QStringLiteral("name"), QString::fromLatin1(format.name) },
            { QStringLiteral("extension"), QString::fromLatin1(format.extension) },
        });
    return list;
}

void ModelExporter::exportModels(const QVariantList& parts, const QString& format, const QUrl& destination)
{
    if (m_busy)
        return;
    std::vector<Part> list;
    for (const QVariant& value : parts) {
        const QVariantMap map = value.toMap();
        Part part;
        part.name = map.value(QStringLiteral("name")).toString().toStdString();
        part.path = map.value(QStringLiteral("file")).toUrl().toLocalFile().toStdString();
        for (const QVariant& texture : map.value(QStringLiteral("textures")).toList()) {
            const QVariantMap t = texture.toMap();
            const QString path = t.value(QStringLiteral("url")).toUrl().toLocalFile();
            if (!path.isEmpty())
                part.textures.push_back({ t.value(QStringLiteral("type")).toString().toStdString(), path.toStdString() });
        }
        if (!part.path.empty())
            list.push_back(std::move(part));
    }
    if (list.empty()) {
        emit finished(false, tr("Nothing to export: pick at least one model."));
        return;
    }

    QString outPath = destination.isLocalFile() ? destination.toLocalFile() : destination.toString();
    for (const Format& f : kFormats)
        if (format == QLatin1String(f.id) && !outPath.endsWith(QLatin1Char('.') + QLatin1String(f.extension), Qt::CaseInsensitive))
            outPath += QLatin1Char('.') + QLatin1String(f.extension);

    m_busy = true;
    emit busyChanged();
    QPointer<ModelExporter> self(this);
    std::thread([self, list, format = format.toStdString(), outPath]() {
        std::string warnings;
        std::string error;
        try {
            error = runExport(list, format, fs::path(outPath.toStdString()), warnings);
        } catch (const std::exception& e) {
            error = e.what();
        }
        const QString message = error.empty()
            ? QObject::tr("Exported %1").arg(QFileInfo(outPath).fileName())
                  + (warnings.empty() ? QString() : QStringLiteral(" · ") + QString::fromStdString(warnings))
            : QString::fromStdString(error);
        if (self)
            QMetaObject::invokeMethod(self.data(), [self, ok = error.empty(), message]() {
                if (!self)
                    return;
                self->m_busy = false;
                emit self->busyChanged();
                emit self->finished(ok, message);
            }, Qt::QueuedConnection);
    }).detach();
}
