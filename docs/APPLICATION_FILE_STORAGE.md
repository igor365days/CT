# APPLICATION file storage API

CT owns the LittleFS volume and all filesystem handles. APPLICATION code must use this public API and must not include LittleFS/FS headers, open platform files, or retain filesystem objects.

## Ownership, paths and mount behavior

- CT provides generic storage operations. APPLICATION owns its data model, registries, references and the decision whether an individual file is disposable.
- Paths are absolute and validated by CT. The current path limit is 63 bytes excluding the terminating NUL; traversal components, control characters, backslash and colon are rejected.
- The first mount uses `LittleFS.begin(false)`. A mount failure is reported and does not request formatting. There is no automatic cleanup at boot or mount.
- CT does not infer ownership from names, extensions or directory layout.

## Capacity snapshot

`commonAppFileCapacity(CommonAppFileCapacity& capacity)` returns total, used and free bytes from one synchronous snapshot.

- All output fields are zeroed before the operation.
- Failure is explicit: mount failure, zero total capacity, or used bytes greater than total.
- On success, `freeBytes = totalBytes - usedBytes`.
- Values are point-in-time observations; later writes can still fail due to filesystem metadata or other operations.
- The existing `commonAppFileFreeBytes(size_t&)` API remains source-compatible and derives its result from the same snapshot.

## Bounded inventory

`commonAppFileInventoryNext(directoryPath, predicate, context, resultPath, resultCapacity, found, isDirectory, fileSize)` scans one directory level and returns at most one matching entry.

- Each result provides an absolute path, file/directory flag and file size. Directory size is reported as zero.
- APPLICATION supplies the predicate, context and fixed output buffer. No directory list or heap-backed collection is created by CT.
- CT closes the entry and directory handles before returning. No LittleFS object or iterator crosses the API boundary.
- A successful result with `found=false` means the scan completed and no entry matched. A false return means the scan was incomplete or the request invalid; cleanup must stop.
- A missing directory is treated as an empty directory. To inspect the root, pass `/`; to descend, pass the returned directory path on the next call.
- Rescan after every mutation. Do not depend on directory order or retain iterators between calls.
- The path bound is 63 bytes plus NUL. The caller's output capacity must include the terminator.
- The operation is synchronous and intended for on-demand diagnostics and maintenance, not polling or background work.

The existing `commonAppFileFindDirectoryEntry()` remains source-compatible, including its original predicate signature (path, directory flag, context). It continues to return only a matching path. The additive metadata-aware inventory API supplies file size without changing existing APPLICATION call sites.

## Safe maintenance operations

`commonAppFileRemoveFile(path)` removes one regular file only.

- CT validates the path, opens the target, rejects directories, closes the file handle and then requests removal.
- A false result indicates invalid path, mount/open failure, directory target or filesystem removal failure.
- APPLICATION must fully read and validate its owning registry and references before deleting. If any required registry data or inventory result is unreadable, invalid or incomplete, do not delete.
- Stop on the first failure and preserve remaining files.

The older `commonAppFileClearDirectory(path)` API is pre-existing and unchanged. It is a flat-directory operation: it removes files in that directory, fails if it encounters a subdirectory, and does not recurse. New maintenance code should prefer inventory plus individual `commonAppFileRemoveFile()` calls so that APPLICATION can validate each ownership decision. CT does not add a recursive wipe, format operation or automatic garbage collector.

## Existing file operations

Existing initialization, open/read/write/close, random-access read, existence, size, rename, remove and replace APIs remain CT-owned and available. This change does not alter the partition table or filesystem layout and does not migrate or erase existing device data.
