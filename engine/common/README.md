# common

Vocabulary shared by all modules: math and value types (`Vec2`, `Rect`, `Color`),
typed asset handles, events used by more than one module, reflection helpers, and a JSON
value type with conversion of any aggregate to and from JSON.

`ember::Json` reads and writes JSON documents. `ember::to_json` and `ember::from_json` convert
a value of any struct to and from JSON with C++26 reflection, so no code is written per type;
members missing in the JSON keep their default values, and errors name the path of the value,
such as `tiles.1.position.x`. Scenes are built on it; see the
[assets README](../services/assets/README.md) for examples.

Everything except the JSON parser and writer (`src/json.cpp`) is defined in the module
interfaces. Every change here affects all modules, so agree on it with the team before
pushing.
