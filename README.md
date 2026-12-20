## Development

### Python development environment

Python is required only for development tools, including Nanopb code generation. It is not required to build or use the Cirmox runtime.

Create an isolated Python virtual environment in the project root.

**Windows:**

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements-dev.txt
```

**Linux:**

```bash
python3 -m venv .venv
./.venv/bin/python -m pip install -r requirements-dev.txt
```

### Protobuf code generation

Cirmox includes the Nanopb generator alongside the Nanopb runtime to maintain version compatibility.

Enable code generation targets during CMake configuration.

**Windows:**

```powershell
cmake -S . -B build -DCIRMOX_BUILD_TESTS=ON -DCIRMOX_ENABLE_PROTOBUF_GENERATOR=ON -DPython3_EXECUTABLE="$PWD/.venv/Scripts/python.exe"
```

**Linux:**

```bash
cmake -S . -B build \
    -DCIRMOX_BUILD_TESTS=ON \
    -DCIRMOX_ENABLE_PROTOBUF_GENERATOR=ON \
    -DPython3_EXECUTABLE="$PWD/.venv/bin/python"
```

Generate Protobuf test fixtures:

```bash
cmake --build build --target cirmox_protobuf_generate_tests
```

Generated `.pb.c` and `.pb.h` files must be committed to the repository. Regenerate these files whenever their corresponding `.proto` or `.options` files change.

Code generation is intentionally separated from regular compilation to avoid unnecessary build dependencies and generation overhead.

### Development conventions

- Use an isolated Python virtual environment.
- Do not commit virtual environments or Python cache files.
- Keep generated Protobuf sources under version control.
- Use the Nanopb generator bundled with Cirmox.
- Keep the Cirmox runtime independent of development tools.


## License

Cirmox is licensed under the Apache License, Version 2.0.
See the [LICENSE](LICENSE) file for details.
