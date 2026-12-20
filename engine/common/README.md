# common

Vocabulary shared by all modules: math and value types (`Vec2`, `Rect`, `Color`),
typed asset handles, events used by more than one module, reflection helpers, and a JSON
value type with conversion of any aggregate to and from JSON.

Everything except the JSON parser and writer (`src/json.cpp`) is defined in the module
interfaces. Every change here affects all modules, so agree on it with the team before
pushing.
