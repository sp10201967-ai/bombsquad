import os
import re

def consolidate():
    src_dir = 'firmware/src'
    files_to_merge = [
        'config.h',
        'sensors.h',
        'pump_control.h',
        'offline_mode.h',
        'mqtt_client.h',
        'sensors.cpp',
        'pump_control.cpp',
        'offline_mode.cpp',
        'mqtt_client.cpp',
        'main.cpp'
    ]

    output_file = 'firmware/arduino/SmartIrrigation/SmartIrrigation.ino'

    internal_headers = {f for f in files_to_merge if f.endswith('.h')}

    external_includes = set()
    combined_content = []

    for filename in files_to_merge:
        filepath = os.path.join(src_dir, filename)
        with open(filepath, 'r') as f:
            lines = f.readlines()

        filtered_lines = []
        for line in lines:
            # Match #include "..."
            match = re.match(r'^\s*#include\s+"([^"]+)"', line)
            if match:
                inc_file = match.group(1)
                if inc_file in internal_headers:
                    continue

            # Match #include <...>
            match_ext = re.match(r'^\s*#include\s+<([^>]+)>', line)
            if match_ext:
                external_includes.add(line.strip())
                continue

            if line.strip() == '#pragma once':
                continue

            filtered_lines.append(line)

        combined_content.append(f"// --- Start of {filename} ---\n")
        combined_content.extend(filtered_lines)
        combined_content.append(f"\n// --- End of {filename} ---\n\n")

    with open(output_file, 'w') as f:
        f.write("// Consolidated Smart Irrigation Firmware for Arduino IDE\n\n")
        # Ensure Arduino.h is first if present
        if "#include <Arduino.h>" in external_includes:
            f.write("#include <Arduino.h>\n")
            external_includes.remove("#include <Arduino.h>")

        for inc in sorted(list(external_includes)):
            f.write(inc + "\n")

        f.write("\n")
        f.writelines(combined_content)

if __name__ == "__main__":
    consolidate()
