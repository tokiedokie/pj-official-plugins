# JSON Message Parser

Decodes JSON (and CBOR, MessagePack, BSON) messages into typed fields.

## Supported Types

- numbers — always `double`, integers included: JSON writes `1.0` as `1`, so a
  field's integer/float split is not stable across messages, while a column
  keeps the type of its first value. Integers above 2^53 lose precision.
- `bool` — boolean values
- strings shorter than 100 characters
- Nested objects flattened with `/` separator (e.g. `pose/position/x`)
- Arrays flattened with bracket notation (e.g. `joints[0]`, `joints[1]`)

## Configuration

- `label_keyed_arrays` (bool, default `false`): arrays of objects carrying a
  string `"label"` (or `"name"`) member are keyed by that label instead of the
  index; when the only other member is `"value"`, it collapses to
  `arr/<label>` = value (the LeRobot/JointState name-value convention).
  Elements without a label, or repeating a label within the same array, keep
  the indexed name. Off by default to keep series names index-based; the
  Foxglove bridge enables it for its json channels.
- `use_embedded_timestamp` (bool, default `false`): use a top-level numeric
  field from the decoded message as the record timestamp. If the field is missing,
  nonnumeric, or outside the supported nanosecond range, use the host-provided
  receive time.
- `timestamp_field_name` (string, default `"timestamp"`): name of that
  top-level field.
- `timestamp_unit` (string, default `"s"`): embedded timestamp unit, one of
  `"s"`, `"ms"`, `"us"`, or `"ns"`. Integer timestamps are converted to
  nanoseconds with integer arithmetic. An unrecognized unit falls back to seconds.

## Encoding

Registered as parser for `"json"` encoding.
