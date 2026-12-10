# Licence keys

Apps built with `CABINET_ENABLE_LICENSING=ON` require a licence key. Without a valid one
they are **read-only**: everything can be opened, searched, printed and exported, nothing
added or changed (the database itself refuses writes). Keys are checked offline.

A key is a small signed record: product, licensee, edition, features, issue date, and
optionally an expiry date and the computer it is tied to. It is signed with Ed25519
(Monocypher); the app holds only the public key.

## Your signing keys

    cmake --build --preset debug --target cabinet-license
    build/debug/tools/license/cabinet-license keygen

- The **private key** goes to `~/.config/cabinet-license/private.key`, readable only by you.
  It signs every key you sell: **back it up**. Lost, you cannot issue keys for the copies
  already installed; leaked, anyone can.
- The **public key** goes to `packaging/license-public.key`: commit it. The build embeds
  it, so rebuild after changing it.

`keygen` never replaces an existing private key unless given `--force` (which invalidates
every key already issued).

## Issuing a key

    cabinet-license issue --licensee "Cabinet Dr Benali" --edition pro \
        --features agenda,billing --expires 2027-12-31 --machine ABCD-EFGH-JKMN-PQRS

Everything but `--licensee` is optional: no `--expires` means no end date, no `--machine`
means any computer. The customer finds their machine code in Settings → Licence. Send the
key as text or as a `.lic` file; they paste or open it in the same place.

`cabinet-license check <key> [--machine CODE]` shows what a key says and whether it is valid.

## In the app

`AppServices.license` (`LicenseManager`) gives `status`, `readOnly`, `licensee`, `edition`,
`expires`, `machineCode` and `hasFeature(name)`. Grey out editing actions with
`readOnly`; gate paid features with `hasFeature()`. Offline checks can be bypassed by a
determined person with the binary: this keeps honest customers honest, it is not DRM.
