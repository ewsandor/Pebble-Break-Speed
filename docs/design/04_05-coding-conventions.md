### 4.5 Coding conventions (INF-7)

- Pebble SDK C style: `prv_` prefix for static functions, `snake_case`, and one module per header
  with a documented public interface.
- No dynamic allocation in the audio path; the core uses caller-owned structs.
- Comments explain intent and platform constraints, not trivial code.
- Logging uses a `BS_LOG` macro: errors only in release, all levels in debug. Audio sample values
  are never logged (MEA-2).
- No abstractions beyond the core/app boundary.
