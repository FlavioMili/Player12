#!/usr/bin/env python3
import os
import re
import datetime
import sys
import argparse

def source_files(directories):
    found = []
    for d in directories:
        for root, _, files in os.walk(d):
            found.extend(os.path.join(root, file) for file in files
                         if file.endswith(('.cpp', '.h')))
    return found

def write_file(filepath, content):
    with open(filepath, 'w') as f:
        f.write(content)

def update_header(filepath, content, pattern, expected_copyright, check):
    """Refresh an existing copyright line; True if a check found it stale."""
    new_content = pattern.sub(f"{expected_copyright}\n", content)
    if new_content == content:
        return False
    if check:
        print(f"[Check Failed] File needs copyright update: {filepath}")
        return True
    write_file(filepath, new_content)
    print(f"Updated {filepath}")
    return False

def add_header(filepath, content, expected_copyright, check):
    """Prepend a missing header; True if a check found it missing."""
    header = (
        "// -----------------------------------------------------------------------------\n"
        "//  Football Management Project\n"
        f"{expected_copyright}\n"
        "//\n"
        "//  This file is part of the Football Management Project.\n"
        "//  See the LICENSE file in the project root.\n"
        "// -----------------------------------------------------------------------------\n\n"
    )
    if check:
        print(f"[Check Failed] File missing copyright header: {filepath}")
        return True
    write_file(filepath, header + content)
    print(f"Added header to {filepath}")
    return False

def process_file(filepath, current_year, check):
    """Handle one source file; True if a check failed for it."""
    with open(filepath, 'r') as f:
        content = f.read()

    expected_copyright = f"//  Copyright (c) 2025 - {current_year} Flavio Milinanni. All Rights Reserved."

    # Regex to find the copyright line and completely remove any old Commit's Author lines we added
    pattern = re.compile(
        r'//\s*Copyright \(c\)\s*[0-9]{4}(?:\s*-\s*[0-9]{4})?\s*Flavio Milinanni\.\s*All Rights Reserved\.\n'
        r'(?://\s*(?:Commit\'s Author\s*:|commit\'s author\s*:|Author\s*:).*\n)?'
    )

    if pattern.search(content):
        return update_header(filepath, content, pattern, expected_copyright, check)
    return add_header(filepath, content, expected_copyright, check)

def main():
    parser = argparse.ArgumentParser(description="Update copyright headers.")
    parser.add_argument('--check', action='store_true', help="Check if any files need updating, exit 1 if they do.")
    args = parser.parse_args()

    current_year = datetime.datetime.now().year

    needs_update = False

    for filepath in source_files(['src', 'test', 'benchmarks']):
        if process_file(filepath, current_year, args.check):
            needs_update = True

    if args.check and needs_update:
        sys.exit(1)
    elif args.check:
        print("All files have up-to-date copyright headers.")
        sys.exit(0)

if __name__ == '__main__':
    main()
