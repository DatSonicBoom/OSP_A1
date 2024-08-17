#!/bin/bash

# -- REMOVE ALL .TXT FILES FROM DESTINATION DIRECTORY

# Define the base directory and target directory
BASE_DIR="/home/ridge/OS/Assignment1/OS-Assignment-Sem2-2024"
TARGET_DIR="${BASE_DIR}/destination_dir"

# Check if the target directory exists, if not, create it
if [ ! -d "${TARGET_DIR}" ]; then
    echo "Directory ${TARGET_DIR} not found. Creating it now..."
    mkdir -p "${TARGET_DIR}"
    echo "Directory ${TARGET_DIR} created."
fi

# Check if there are any .txt files in the target directory
if ls "${TARGET_DIR}"/*.txt 1> /dev/null 2>&1; then
    # Remove all .txt files in the target directory
    rm "${TARGET_DIR}"/*.txt
    # Print a message indicating completion
    echo "All .txt files removed from ${TARGET_DIR}"
else
    # Print an error message if no .txt files are found
    echo "Error: No .txt files found in ${TARGET_DIR}"
fi