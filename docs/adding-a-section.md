# Adding a section

A section is a sidebar entry with its page: usually a list beside a form. Build it from
the bottom up, with tests at each layer. "Client" is the example; replace it with yours.

## 1. Domain (`src/core/domain/Client.*`)

A plain struct and its rules, QtCore only:

```cpp
struct Client {
    QUuid id;              // managed by the data layer
    QString name;
    QString email;
    QDateTime createdAt;   // managed by the data layer
    QDateTime updatedAt;
    bool operator==(const Client&) const = default;
};

enum class ClientProblem { MissingName, InvalidEmail };

Client normalized(Client client);                         // trim, canonical forms
std::vector<ClientProblem> validate(const Client& client); // empty when valid
```

Money is `qint64` minor units; parse typed text with `core::parseDecimal`. Searchable
records store `normalizeForSearch(...)` of their text. Test in `tests/core/tst_client.cpp`.

## 2. Migration (`src/data/migrations/0002_clients.sql`)

```sql
CREATE TABLE client (
    id          TEXT PRIMARY KEY NOT NULL,  -- UUIDv7
    name        TEXT NOT NULL CHECK (name <> ''),
    email       TEXT,
    search_text TEXT NOT NULL DEFAULT '',
    created_at  TEXT NOT NULL CHECK (created_at IS strftime('%Y-%m-%dT%H:%M:%fZ', created_at)),
    updated_at  TEXT NOT NULL CHECK (updated_at IS strftime('%Y-%m-%dT%H:%M:%fZ', updated_at))
) STRICT;
```

Add it to `src/data/CMakeLists.txt`. Never edit a migration once committed: add another.

## 3. Repository (`src/data/repositories/ClientRepository.*`)

`list(search)`, `findById(id)`, `create(input)`, `update(input)`, `remove(id)`. Each
normalizes and validates (throwing `ValidationError<core::ClientProblem>`), binds every
value, wraps its body in `detail::guarded` and returns what was stored. Test it against an
in-memory database with all migrations (`tests/data/`).

## 4. Services (`src/NotaMed/App/AppServices.*`)

Add the repository as a member built from the database, an accessor, and a
`notifyClientsChanged()` with its `clientsChanged()` signal.

## 5. Controller and list model (`src/NotaMed/App/controllers`, `models/`)

- `ClientListModel` (`QAbstractListModel`, `QML_ELEMENT`): `search`, roles, `count`;
  reloads on `clientsChanged`. It only reads.
- `ClientFormController` (`QObject`, `QML_ELEMENT`): one `Q_PROPERTY(... MEMBER ... NOTIFY
  changed)` per field (text as typed), `errors` (field → `tr()` message), `modified`,
  `isNew`, and `startNew()`, `load(id)`, `discard()`, `save()`, `clearError(field)`; signal
  `saved(id)`. Dates go through `FormDates.h`.

Test both with `TestEnvironment` (`tests/app/`), and the list with `QAbstractItemModelTester`.

## 6. Page (`src/NotaMed/App/pages/ClientsPage.qml`, `ClientDetail.qml`)

```qml
MasterDetailPage {
    id: page
    hasUnsavedChanges: form.modified
    discardText: qsTr("The changes made to this client have not been saved.")
    emptyIcon: "clients"
    emptyTitle: qsTr("Select a client")
    onLoadRequested: (id) => form.load(id)
    onNewRequested: form.startNew()
    onDiscardRequested: form.discard()

    ClientListModel { id: clients; search: searchField.text }
    ClientFormController { id: form; onSaved: (id) => page.showItem(id) }

    SearchField { id: searchField; Layout.fillWidth: true }
    ListView { Layout.fillWidth: true; Layout.fillHeight: true; model: clients /* … */ }

    detail: ClientDetail { anchors.fill: parent; form: form }
}
```

The detail is a `ScrollView` of `Card`s holding `FormField`s, each bound to a controller
property, with `onTextEdited: { form.name = text; form.clearError("name") }`.

## 7. Wire it

- `AppShell.qml`: an entry in `sections` (key, icon, title), a `Component`, a line in the
  `Loader`. Add an icon path to `Icon.qml` if needed.
- Register the new files in `src/NotaMed/App/CMakeLists.txt`.
- Run the `NotaMed_lupdate` target, translate (`tools/fill_translations.py`), rebuild.
- Add a step to `tests/app/tst_app.cpp` that opens the section and takes a screenshot.
