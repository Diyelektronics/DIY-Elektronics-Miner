
import re
from pathlib import Path

Import("env")

project_dir = Path(env.subst("$PROJECT_DIR"))
version_file = project_dir / "src" / "version.h"

content = version_file.read_text(encoding="utf-8")

match = re.search(
    r'#define\s+CURRENT_VERSION\s+"([^"]+)"',
    content
)

if not match:
    raise RuntimeError("CURRENT_VERSION not found")

build_version = match.group(1)

print("DIY Elektronics Miner: " + build_version)

env.Append(
    BUILD_FLAGS=[
        '-D AUTO_VERSION=\\"' + build_version + '\\"'
    ]
)
