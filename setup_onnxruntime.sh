#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")"

model_name="announcement_timing_model.onnx"
mkdir -p model
if [[ -f "models/${model_name}" ]]; then
    mv -n "models/${model_name}" model/
elif [[ -f "${model_name}" ]]; then
    mv -n "${model_name}" model/
fi

version="1.27.0"
package="microsoft.ml.onnxruntime"
url="https://api.nuget.org/v3-flatcontainer/${package}/${version}/${package}.${version}.nupkg"
destination="${1:-third_party/onnxruntime}"

if [[ -s "${destination}/include/onnxruntime_cxx_api.h" &&
      -s "${destination}/lib/libonnxruntime.so" ]]; then
    exit 0
fi

if [[ "${destination}" != third_party/onnxruntime ]]; then
    echo "ONNX Runtime headers or library missing under ${destination}." >&2
    exit 1
fi

case "$(uname -s):$(uname -m)" in
    Linux:x86_64) platform="linux-x64" ;;
    Linux:aarch64) platform="linux-arm64" ;;
    *)
        echo "Automatic ONNX Runtime setup supports x86-64 and ARM64 Linux." >&2
        exit 1
        ;;
esac

temporary_dir="$(mktemp -d)"
trap 'rm -rf "${temporary_dir}"' EXIT

archive="${temporary_dir}/onnxruntime.nupkg"
curl --fail --location --silent --show-error --retry 2 "${url}" --output "${archive}"
unzip -qj "${archive}" 'build/native/include/*.h' -d "${temporary_dir}/include"
unzip -qj "${archive}" "runtimes/${platform}/native/*.so" -d "${temporary_dir}/lib"

# Match the library's Linux SONAME when the executable loads it.
mkdir -p "${destination}/include" "${destination}/lib"
mv -f "${temporary_dir}/include/"*.h "${destination}/include/"
mv -f "${temporary_dir}/lib/libonnxruntime_providers_shared.so" "${destination}/lib/"
ln -sfn libonnxruntime.so "${destination}/lib/libonnxruntime.so.1"
mv -f "${temporary_dir}/lib/libonnxruntime.so" "${destination}/lib/"

echo "Installed ONNX Runtime ${version} in ${destination}"
