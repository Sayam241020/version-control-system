# Mini Version Control System

## Project Overview
This project is a simplified version control system that mimics basic Git functionalities, enabling users to initialize repositories, add files, commit changes, and checkout specific commits. It includes additional features for hashing files, viewing file contents, and managing the directory structure.

## Features Implemented

1. **Initialize Repository (`init`)**  
   - **Command:** `./mygit init`
   - Initializes a new repository by creating a `.mygit` directory, setting up the structure to store objects, metadata, and references.

2. **Hash Object (`hash-object`)**  
   - **Command:** `./mygit hash-object [-w] <filename>`
   - Computes the SHA-1 hash of a file. With `-w`, stores the file as a blob object in the repository.

3. **Display File (`cat-file`)**  
   - **Command:** `./mygit cat-file <flag> <file_sha>`
   - **Flags:**
     - `-p`: Prints the file content.
     - `-s`: Displays the file size.
     - `-t`: Shows the object type.

4. **Write Directory Tree (`write-tree`)**  
   - **Command:** `./mygit write-tree`
   - Saves the current directory structure as a tree object and returns its SHA-1 hash.

5. **List Directory Tree (`ls-tree`)**  
   - **Command:** `./mygit ls-tree [--name-only] <tree_sha>`
   - Lists the contents of a tree object (directory). With `--name-only`, only names are shown.

6. **Stage Files (`add`)**  
   - **Command:** `./mygit add <file(s)>` or `./mygit add .`
   - Adds files or directories to the staging area for the next commit.

7. **Commit Changes (`commit`)**  
   - **Command:** `./mygit commit -m <message>`
   - Creates a commit object, saving the state of staged files with an optional message.

8. **View Commit History (`log`)**  
   - **Command:** `./mygit log`
   - Displays all previous commits in reverse chronological order.

9. **Checkout Commit (`checkout`)**  
   - **Command:** `./mygit checkout <commit_sha>`
   - Restores the project state to a specified commit.

## Assumptions

- The SHA-1 hash is computed using the C++ SHA-1 library.
- Only files staged via `add` will be tracked.
- Directory structure must be manually maintained to avoid conflicts.

## Installation and Execution

1. **Compile the Code**  
   Use the provided `makefile` to compile the code:
   ```
   make clean
   make run
   ```

2. **Run Commands**  
   Use `./mygit` <command> to run various commands, such as:
   ```
   ./mygit init
   ./mygit add <file(s)>
   ./mygit commit -m "Initial commit"
   ```
