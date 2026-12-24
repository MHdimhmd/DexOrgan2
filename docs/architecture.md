# Architecture

## Layers

- `core`: filesystem scanning, classification, preview, transfer safety, history and icon defaults.
- `platform`: reserved for Windows-specific integration and extension points.
- `ui`: Qt Widgets presentation, glass rendering and interaction.
- `database`: SQLite-backed operation history (currently implemented in `HistoryStore`).
- `assets` and `config`: local monochrome icon assets and initial configuration templates.

## Threading

File scans and organization operations initiated by the Qt UI run in a worker `QThread`. The UI receives results through queued `QMetaObject::invokeMethod` calls. The CLI is intentionally preview-only.

## File movement

The organizer builds immutable-looking preview proposals, then revalidates the source immediately before execution. It uses no-replace rename semantics for same-volume transfers. A failed rename falls back to a temporary copy, size and byte comparison, no-replace publication, and source removal. Each operation is recorded in SQLite before the move and finalized after the result is known.

## Current boundaries

The first milestone intentionally keeps scanning non-recursive and does not discover installed applications from Start Menu or Registry. JSON files are templates and are not yet a runtime rules loader. The UI exposes the completed core flow but does not yet include all advanced authoring screens.
