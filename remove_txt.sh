#!/bin/bash

# -- REMOVE ALL .TXT FILES FROM DESTINATION DIRECTORY

# Define the target directory
TARGET_DIR="/home/ridge/OS/Assignment1/OS-Assignment-Sem2-2024/destination_dir"

# Remove all .txt files in the target directory
rm "${TARGET_DIR}"/*.txt

# Optional: Print a message indicating completion
echo "All .txt files removed from ${TARGET_DIR}"

