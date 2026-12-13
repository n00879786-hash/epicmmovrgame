#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

rm -rf build release
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure

mkdir -p release/EpicMMO-VR
cp build/epicmmovr_server build/epicmmovr_client README.md LICENSE release/EpicMMO-VR/
cat > release/EpicMMO-VR/run_server.sh <<'EOF'
#!/usr/bin/env bash
exec "$(dirname "$0")/epicmmovr_server" 7777
EOF
cat > release/EpicMMO-VR/run_client.sh <<'EOF'
#!/usr/bin/env bash
exec "$(dirname "$0")/epicmmovr_client" --host "${1:-127.0.0.1}" --port "${2:-7777}" --name "${3:-Traveler}" "${@:4}"
EOF
chmod +x release/EpicMMO-VR/*.sh
tar -C release -czf "release/epicmmovrgame-linux-x86_64.tar.gz" EpicMMO-VR
sha256sum "release/epicmmovrgame-linux-x86_64.tar.gz" \
  > "release/epicmmovrgame-linux-x86_64.tar.gz.sha256"

echo "Release package: $ROOT/release/epicmmovrgame-linux-x86_64.tar.gz"
