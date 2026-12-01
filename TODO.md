# TODO

## Data / Text

### `DCL/Data/Text/TDCLClParagraph.cpp`
- **Picture styles in copy constructor** (lines 101, 118): Copying a
  `TDCLRichText` with a picture style (`theStyleRef.IsPicture()`) throws
  `DCLNotImplementedError` for both single-style (`viewFont`) and multi-style
  (`styles` array) paragraphs.
- **`Catenate( const TDCLRichText& inAlter )`** (line 133): Empty stub; needs
  implementation to concatenate rich text paragraphs.
- **Picture styles in `SetStyle`** (line 306): Applying a picture style
  (`inStyle.IsPicture()`) to a single character throws `DCLNotImplementedError`.

## Link & Dock Protocol

### `DCL/Link/TDCLDockLink.cpp`
- **Password failure handling** (line 274): `#warning fix this?` — After 3
  failed password attempts and sending `kBadPassword_Err`, the code throws
  `DCLBadDockCmd`. Review whether a more appropriate exception or error handling
  flow should be used.

### `DCL/Link/Dock_Commands/TDCLDockCmdBackupIDs.cpp`
- **Incomplete command implementation** (line 40): `#warning to finish` —
  `TDCLDockCmdBackupIDs` constructor and destructor are stubs; the command needs
  to be finished.

### `DCL/Link/Link_Engines/TDCLBrowseEngine.cpp`
- **Windows file filters** (line 244): `#warning move the windows filters at the
  file level` — `kDGetFilters` currently always replies with `kNILREF`. Move
  Windows filter handling down to the file level and return actual filters.

### `DCL/Link/Link_Engines/TDCLSyncEngine.cpp`
- **System patches synchronization** (line 431): When `DoSynchronizePatches()`
  is true, throws `DCLNotImplementedError`. Needs implementation for
  synchronizing system patches.
- **Packages synchronization** (line 460): In `TransitionFromWFPackageIDs`,
  receiving `kDPackageIDList` throws `DCLNotImplementedError`. Needs
  implementation for synchronizing packages.
- **Synchronization preferences** (line 1000): When `!mSyncAll`, user
  synchronization preferences are not yet checked before proceeding with a
  source.
- **Multiple keys & sorting in `SyncEntries`** (line 1180):
  `SyncEntries()` has an empty loop with `#warning handle multiple keys` and
  `#warning optimize by sorting.`.
- **Adding new entries** (line 1288): In `SyncNextEntry()`, after syncing
  existing entries on the Newton, adding new entries (`#warning TODO: add
  entries`) is skipped and it proceeds directly to `SyncNextSoup()`.

## NewtonScript Objects

### `DCL/NS_Objects/Objects/TDCLNSObject.cpp`
- **Weak references** (line 38): `AddWeakRef` and `RemoveWeakRef` are empty
  stubs; weak reference tracking needs to be implemented.

### `DCL/NS_Objects/Objects/TDCLNSBinary.cpp`
- **Compressed binaries** (lines 64, 535): General `#warning TODO: handle
  compressed binaries` at file level, and in NSOF decoding (`isCompressed`
  branch) throws `DCLNotImplementedError` (`#warning Could the Newton send us
  compressed binaries?`).

## Packages

### `DCL/Package/UDCLPaperback.cpp`
- **Paperback chunkify offsets** (line 475): `#warning we should fix that once
  David Fedor remembers about this chunkify magic` — Currently splits text
  into fixed 2000-character chunks in the `cs` array; verify/fix the exact
  Paperback chunking algorithm.
