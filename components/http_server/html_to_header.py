# html_to_header.py
# A beautifully simple script to turn a perfectly good HTML file
# into a monstrosity of a C header file. Because why not?

import sys
import os

def convert_html_to_header(input_path, output_path):
    """
    Reads an HTML file and converts its content into a C unsigned char array
    in a header file. It also creates a variable for the length of the array.
    """
    try:
        with open(input_path, 'rb') as f_in:
            html_content = f_in.read()
    except FileNotFoundError:
        print(f"Error: Input file not found at '{input_path}'")
        sys.exit(1)

    # Get the base name of the input file to create variable names
    base_name = os.path.splitext(os.path.basename(input_path))[0]
    array_name = base_name
    len_name = f"{base_name}_len"
    guard_name = f"{base_name.upper()}_H"
    print(f"Base name for variables: {base_name}")
    print(f"Array name: {array_name}, Length name: {len_name}, Guard name: {guard_name}")
    with open(output_path, 'w') as f_out:
        # Write the header guard
        f_out.write(f"#ifndef {guard_name}\n")
        f_out.write(f"#define {guard_name}\n\n")
        f_out.write("#include <stddef.h> // For size_t\n\n")

        # Write the length of the content
        f_out.write(f"const size_t {len_name} = {len(html_content)};\n\n")

        # Start the byte array
        f_out.write(f"const unsigned char {array_name}[] = {{\n    ")

        # Write the content as a C byte array
        line_len = 0
        for byte in html_content:
            f_out.write(f"0x{byte:02x}, ")
            line_len += 1
            if line_len >= 16:
                f_out.write("\n    ")
                line_len = 0
        
        # Finish the array and the header file
        f_out.write("\n};\n\n")
        f_out.write(f"#endif // {guard_name}\n")

    print(f"Successfully converted '{input_path}' to '{output_path}'")

if __name__ == "__main__":
    if len(sys.argv) != 3:
        print("Usage: python html_to_header.py <input_html_file> <output_header_file>")
        sys.exit(1)

    input_file = sys.argv[1]
    output_file = sys.argv[2]
    convert_html_to_header(input_file, output_file)
