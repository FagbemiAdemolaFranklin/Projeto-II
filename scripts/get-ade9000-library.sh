#!/usr/bin/env bash
# Downloads Analog Devices' ADE9000 Arduino library into lib/ADE9000API.
# It is Analog Devices' copyright, so it is fetched rather than stored here.
set -euo pipefail

commit=69ccfb8aa48d428ce4e0da61f4a1b63d12783ac7  # Pinned, so builds don't change
source="https://raw.githubusercontent.com/voelkerb/smartmeter/$commit/Firmware/Analog%20Devices%20API/ADE9000API_Test"
target="$(cd "$(dirname "$0")/.." && pwd)/lib/ADE9000API"

mkdir -p "$target"
for file in ADE9000API.cpp ADE9000API.h ADE9000RegMap.h ADE9000CalibrationInputs.h; do
  curl --fail --silent --show-error --location --output "$target/$file" "$source/$file"
done
echo "ADE9000 library saved to $target"
