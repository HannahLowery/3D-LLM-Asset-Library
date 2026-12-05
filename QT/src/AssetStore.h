#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>

// Characters, closet items, ownership and the current outfit.
//
// Ownership: an item with an empty owner belongs to "All" and shows for every
// character; an item owned by a character only shows while that character is selected.
//
// Outfit: one character at a time. Any number of items per category can be selected; they
// wait in line in the order they were picked. The first visiblePerCategory of them are
// "showing": the carousel arrows cycle the worn one among those, and its X takes the worn one
// off so the next one in line moves up.
//
// Storage: the closet lives in Postgres through the backend (Backend_py). Uploads are queued
// and run in order; an item gets its database id (a UUID) once it is saved, and its files are
// downloaded to a local cache the first time it is worn. With the backend offline everything
// still works for the session, in memory.
class AssetStore : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList characters READ characters NOTIFY changed)
    Q_PROPERTY(QStringList categories READ categories NOTIFY changed)
    Q_PROPERTY(QString currentCharacterId READ currentCharacterId WRITE setCurrentCharacterId NOTIFY currentCharacterChanged)
    Q_PROPERTY(QVariantMap currentCharacter READ currentCharacter NOTIFY currentCharacterChanged)
    // Goes up on every change, so QML bindings that call the functions below refresh
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    // The item worn in each category: [{ id, category, name, file, textures }]
    Q_PROPERTY(QVariantList outfit READ outfit NOTIFY outfitChanged)
    // How many selected items per category take part in the carousel
    Q_PROPERTY(int visiblePerCategory READ visiblePerCategory CONSTANT)

public:
    explicit AssetStore(QObject* parent = nullptr);

    // ---- Adding (textures: list of { type, url }) ----
    Q_INVOKABLE QString addCharacter(const QString& name, const QString& description,
                                     const QUrl& modelFile, const QVariantList& textures);
    // owner: a character id, or "" for All
    Q_INVOKABLE QString addItem(const QString& name, const QString& description, const QString& category,
                                const QString& owner, const QUrl& modelFile, const QVariantList& textures);
    // View → Refresh: reloads drawers, characters and clothes from the database (changes made
    // by other people show up). What is selected stays selected if it still exists.
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void addCategory(const QString& name);
    // Right-click → Delete on a drawer: only empty drawers the user added (not the built-in ones)
    Q_INVOKABLE void removeCategory(const QString& name);
    Q_INVOKABLE bool isDefaultCategory(const QString& name) const;
    // Items in a category for any owner (a drawer with items can't be deleted)
    Q_INVOKABLE int categoryItemCount(const QString& name) const;

    // ---- Editing / deleting ----
    Q_INVOKABLE void updateItem(const QString& id, const QString& name, const QString& description,
                                const QString& category, const QString& owner);
    Q_INVOKABLE void removeItem(const QString& id);
    Q_INVOKABLE void updateCharacter(const QString& id, const QString& name, const QString& description);
    // The character's items move to All
    Q_INVOKABLE void removeCharacter(const QString& id);
    Q_INVOKABLE int ownedItemCount(const QString& characterId) const;

    // ---- Looking up ----
    // Items of a category the current character can see: its own items plus items for All
    Q_INVOKABLE QVariantList itemsFor(const QString& category) const;
    Q_INVOKABLE QVariantMap character(const QString& id) const;
    Q_INVOKABLE QVariantMap item(const QString& id) const;

    // ---- Outfit ----
    // Returns 1 when selected (showing), 2 when selected but waiting in line, 0 when deselected
    Q_INVOKABLE int toggleSelected(const QString& itemId);
    // 0 = not selected, otherwise its place in line (1-based); above visiblePerCategory = waiting
    Q_INVOKABLE int selectionNumber(const QString& itemId) const;
    Q_INVOKABLE bool isWorn(const QString& itemId) const;
    Q_INVOKABLE int selectedCount(const QString& category) const;
    // How many of the category are in the carousel (at most visiblePerCategory)
    Q_INVOKABLE int showingCount(const QString& category) const;
    Q_INVOKABLE int activeNumber(const QString& category) const;   // 1-based
    Q_INVOKABLE void cycle(const QString& category, int step);
    // Takes off the worn item; the next one in line takes its place
    Q_INVOKABLE void removeWorn(const QString& category);
    Q_INVOKABLE QStringList selectedIds() const;
    // The item worn in each category (the one the carousel shows), downloaded or not
    Q_INVOKABLE QStringList wornIds() const;
    // What the agent decided: action "select" or "deselect". Returns how many items changed
    Q_INVOKABLE int applyAgentResult(const QString& action, const QStringList& ids);

    QVariantList characters() const { return m_characters; }
    QStringList categories() const { return m_categories; }
    QString currentCharacterId() const { return m_currentCharacterId; }
    void setCurrentCharacterId(const QString& id);
    QVariantMap currentCharacter() const { return character(m_currentCharacterId); }
    int revision() const { return m_revision; }
    QVariantList outfit() const;
    int visiblePerCategory() const { return 5; }

signals:
    void changed();
    void currentCharacterChanged();
    void outfitChanged();
    // The viewport should show this character (an empty file = the default mesh)
    void loadCharacterRequested(const QUrl& file, const QVariantList& textures);
    // Saving / loading with the backend: something the user should know
    void syncMessage(const QString& text, bool isError);

private:
    using Step = std::function<void()>;

    QString nextId(const QString& prefix);
    int itemIndex(const QString& id) const;
    int characterIndex(const QString& id) const;
    bool visibleToCurrent(const QVariantMap& item) const;
    void deselect(const QString& itemId);
    // Drops selected items the current character can't see, or that changed category
    void pruneSelection();
    void notify(bool outfitTouched);

    // ---- Backend sync ----
    void loadFromServer();
    QVariantMap fromServer(const QVariantMap& model) const;
    // Changes the entry (character or item) with this id; false if there is none
    bool updateEntry(const QString& id, const std::function<void(QVariantMap&)>& change);
    QVariantMap entry(const QString& id) const;
    // Makes the model's files local: true if they already are (now), false if downloading
    bool prepareLocal(const QString& id);
    void downloaded(const QString& id);
    void enqueue(std::function<void(Step next)> operation);
    void runQueue();
    QString resolve(const QString& id) const;
    void rename(const QString& oldId, const QString& newId);
    void uploadNew(const QString& localId);
    void pushChanges(const QString& id);
    void deleteRemote(const QString& id);

    QVariantList m_characters;
    QVariantList m_items;
    QStringList m_categories;
    QStringList m_defaultCategories;      // is_default in closet_categories
    QString m_currentCharacterId;
    // category -> selected item ids (in selection order) and the index being worn
    QHash<QString, QStringList> m_selected;
    QHash<QString, int> m_active;
    int m_revision = 0;
    int m_nextId = 1;

    bool m_wasOnline = false;
    bool m_announceRefresh = false;       // say "up to date" when a Refresh finishes
    QStringList m_unsavedCategories;      // drawers added here that aren't in the database (yet)
    QSet<QString> m_downloading;
    QList<std::function<void(Step)>> m_queue;
    bool m_queueBusy = false;
    QHash<QString, QString> m_renamed;   // session id -> database id
};
