# Testing

The portable test executable covers:

- Extension-based and keyword-based classification.
- User-rule priority and keyword-before-extension priority.
- Non-recursive scanning.
- Unknown and protected file exclusion.
- Preview creation.
- Same-volume move and SQLite transaction recording.
- Undo and refusal to overwrite an occupied original path.
- Conflict-safe destination naming and preservation of an existing destination file.
- Default Media icon assignment.

Run:

```bash
ctest --test-dir build --output-on-failure
```

Windows-only acceptance tests remain required for Qt painting, native frameless-window behavior, DWM backdrop fallback, DPI scaling, Explorer shortcut discovery, Windows file attributes, and full cross-volume transfer behavior.
