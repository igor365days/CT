# APPLICATION file storage API

CT owns LittleFS and exposes bounded file operations to the selected APPLICATION. APPLICATION code must not open LittleFS directly.

## Find one directory entry

`commonAppFileFindDirectoryEntry(directoryPath, predicate, context, resultPath, resultCapacity, found)` scans a directory and returns at most one matching entry path.

- The API owns and closes all LittleFS `File` handles.
- The callback receives a bounded absolute path, directory flag and caller context; it must not retain filesystem handles or pointers.
- The caller can remove the returned path and repeat the scan. Each call opens a fresh directory iterator, so removal cannot invalidate an active iterator.
- `found=false` with a successful return means the directory was scanned and no entry matched.
- A false return means invalid arguments, mount/open/read/path validation or output-capacity failure; callers must stop cleanup and preserve remaining files.
- No directory listing, heap-backed collection or worker task is created by COMMON. LittleFS's `String` return from `File::name()` remains local to the API call.
- Use only for on-demand operations. Do not poll or enumerate directories in a background task.

This API is intended for safe APPLICATION cleanup workflows that first validate and commit their own registry, then repeatedly locate and remove one unreferenced entry. It does not itself decide whether a file is safe to delete.
