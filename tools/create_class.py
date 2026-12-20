# SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
# SPDX-License-Identifier: Apache-2.0

import re
import sys
from datetime import datetime
from pathlib import Path

COPYRIGHT = """// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0"""
NAMESPACE = "Cirmox"

directory = Path(sys.argv[1]).resolve()
class_path = Path(sys.argv[2].strip().replace("\\", "/"))

if class_path.is_absolute() or ".." in class_path.parts:
    sys.exit("Invalid class path")

name = class_path.name

if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name):
    sys.exit("Invalid class name")

if directory.is_file():
    directory = directory.parent

component = next(
    (
        path for path in (directory, *directory.parents)
        if (path / "Public").is_dir()
           and (path / "Private").is_dir()
    ),
    None
)

if component is None:
    sys.exit("Cirmox component not found")

relative = directory.relative_to(component)

if relative.parts:
    if relative.parts[0] not in ("Public", "Private"):
        sys.exit("Select Public or Private directory")

    is_public = relative.parts[0] == "Public"
    relative = Path(*relative.parts[1:])

    if is_public and relative.parts and relative.parts[0] == NAMESPACE:
        relative = Path(*relative.parts[1:])

relative = relative / class_path.parent

header = component / "Public" / NAMESPACE / relative / f"{name}.h"
source = component / "Private" / relative / f"{name}.cpp"

if header.exists() or source.exists():
    sys.exit("Class already exists")

header.parent.mkdir(parents=True, exist_ok=True)
source.parent.mkdir(parents=True, exist_ok=True)

include_path = header.relative_to(component / "Public").as_posix()

header.write_text(f"""{COPYRIGHT}

#pragma once

namespace {NAMESPACE}
{{
    class {name}
    {{
    public:

    private:

    }};
}}
""", encoding="utf-8")

source.write_text(f"""{COPYRIGHT}

#include "{include_path}"

namespace {NAMESPACE}
{{

}}
""", encoding="utf-8")

print(f"Created: {header}")
print(f"Created: {source}")
