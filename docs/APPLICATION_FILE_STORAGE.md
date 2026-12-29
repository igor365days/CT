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

`commonAppFileInventoryNext(directoryPath, afterPath, resultPath, resultCapacity, found, isDirectory, fileSize)` returns the lexicographically next direct child without an APPLICATION callback. Pass `nullptr` or an empty string for `afterPath` on the first call, then pass the previously returned path to continue.

- Each result provides an absolute path, file/directory flag and file size. Directory size is reported as zero. Use canonical directory paths without a trailing slash or repeated slash; `/` is the root exception.
- APPLICATION supplies a continuation path and fixed output buffer, then filters each returned entry after the call completes. No directory list or heap-backed collection is created by CT. The filesystem's `String` result from `File::name()` remains temporary and local to each entry.
- CT closes the entry and directory handles before returning. No APPLICATION callback is invoked while a LittleFS handle is open; no LittleFS object or iterator crosses the API boundary.
- Each call scans the complete directory and selects the lexicographically smallest path greater than `afterPath`. This makes continuation deterministic regardless of LittleFS enumeration order. Each call costs O(N) directory work; a complete walk by repeated calls costs O(N²), trading CPU time for fixed memory and closed handles.
- A successful result with `found=false` means the scan completed and no later entry matched. A false return means the scan was incomplete or the request invalid; cleanup must stop.
- A missing or unopenable directory is an error, not an empty result, because a missing path and some filesystem I/O failures cannot be distinguished safely. An existing empty directory returns success with `found=false`. To inspect the root, pass `/`; to descend, pass the returned directory path on the next call.
- No iterator or handle is retained between calls. The caller owns the continuation path; the same buffer may be used for `afterPath` and `resultPath`. After a mutation, restart with an empty cursor so newly added or renamed entries are not skipped.
- The path bound is 63 bytes plus NUL. The caller's output capacity must include the terminator.
- Directory scans close CT's single shared APPLICATION file slot before opening the directory. Do not call inventory/find while an upload or other shared-slot file operation is active. The operation is synchronous and intended for on-demand diagnostics and maintenance, not polling or background work.

The existing `commonAppFileFindDirectoryEntry()` remains source-compatible, including its original predicate signature (path, directory flag, context). Its predicate now runs only after the bounded inventory call has returned and all filesystem handles are closed. The predicate should be a side-effect-free filter over the supplied path/type/size/context; it must not mutate the directory or open a persistent shared file slot. This preserves the contract while making callback-driven lookup deterministic; the legacy find operation may rescan the directory for each candidate. The metadata-aware inventory API is additive and is preferred for complete enumeration.

## Safe maintenance operations

`commonAppFileRemoveFile(path)` removes one regular file only.

- CT validates the path, opens the target, rejects directories, closes the file handle and then requests removal.
- A false result indicates invalid path, mount/open failure, directory target or filesystem removal failure.
- APPLICATION must fully read and validate its owning registry and references before deleting. If any required registry data or inventory result is unreadable, invalid or incomplete, do not delete.
- Stop on the first failure and preserve remaining files.

The older `commonAppFileClearDirectory(path)` API is pre-existing and unchanged. It is a flat-directory operation: it removes files in that directory, fails if it encounters a subdirectory, and does not recurse. New maintenance code should prefer inventory plus individual `commonAppFileRemoveFile()` calls so that APPLICATION can validate each ownership decision. CT does not add a recursive wipe, format operation or automatic garbage collector.

## Existing file operations

Existing initialization, open/read/write/close, random-access read, existence, size, rename, remove and replace APIs remain CT-owned and available. This change does not alter the partition table or filesystem layout and does not migrate or erase existing device data.
