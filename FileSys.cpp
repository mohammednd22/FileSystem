// Computing Systems: File System
// Implements the file system commands that are available to the shell.

#include <cstring>
#include <iostream>
using namespace std;

#include "FileSys.h"
#include "BasicFileSys.h"
#include "Blocks.h"

// mounts the file system
void FileSys::mount() {
  bfs.mount();
  curr_dir = 1;  // home directory is always block 1
}

// unmounts the file system
void FileSys::unmount() {
  bfs.unmount();
}

// make a directory
void FileSys::mkdir(const char *name)
{
    // Check if name is too long
    if (strlen(name) > MAX_FNAME_SIZE) {
        cout << "ERROR: File name is too long" << endl;
        return;
    }
    
    // Check if file already exists
    if (find_file(name) != 0) {
        cout << "ERROR: File exists" << endl;
        return;
    }
    
    // Get a free block for the new directory
    short new_block = bfs.get_free_block();
    if (new_block == 0) {
        cout << "ERROR: Disk is full" << endl;
        return;
    }
    
    // Read current directory to check if it's full
    struct dirblock_t curr_dirblock;
    bfs.read_block(curr_dir, (void *) &curr_dirblock);
    
    if (curr_dirblock.num_entries >= MAX_DIR_ENTRIES) {
        bfs.reclaim_block(new_block);  // reclaim the block we allocated
        cout << "ERROR: Directory is full" << endl;
        return;
    }
    
    // Initialize the new directory block
    struct dirblock_t new_dirblock;
    new_dirblock.magic = DIR_MAGIC_NUM;
    new_dirblock.num_entries = 0;
    for (int i = 0; i < MAX_DIR_ENTRIES; i++) {
        new_dirblock.dir_entries[i].block_num = 0;
    }
    
    // Write the new directory block
    bfs.write_block(new_block, (void *) &new_dirblock);
    
    // Add entry to current directory
    add_to_directory(name, new_block);
}

// switch to a directory
void FileSys::cd(const char *name)
{
    short target_block = find_file(name);
    
    // Check if file exists
    if (target_block == 0) {
        cout << "ERROR: File does not exist" << endl;
        return;
    }
    
    // Check if it's a directory
    if (!is_directory(target_block)) {
        cout << "ERROR: File is not a directory" << endl;
        return;
    }
    
    // Change to the directory
    curr_dir = target_block;
}

// switch to home directory
void FileSys::home() {
    curr_dir = 1;  // home directory is always block 1
}

// remove a directory
void FileSys::rmdir(const char *name)
{
    short target_block = find_file(name);
    
    // Check if file exists
    if (target_block == 0) {
        cout << "ERROR: File does not exist" << endl;
        return;
    }
    
    // Check if it's a directory
    if (!is_directory(target_block)) {
        cout << "ERROR: File is not a directory" << endl;
        return;
    }
    
    // Check if directory is empty
    if (!is_directory_empty(target_block)) {
        cout << "ERROR: Directory is not empty" << endl;
        return;
    }
    
    // Remove from current directory and reclaim block
    remove_from_directory(name);
    bfs.reclaim_block(target_block);
}

// list the contents of current directory
void FileSys::ls()
{
    struct dirblock_t dirblock;
    bfs.read_block(curr_dir, (void *) &dirblock);
    
    for (unsigned int i = 0; i < dirblock.num_entries; i++) {
        if (dirblock.dir_entries[i].block_num != 0) {
            cout << dirblock.dir_entries[i].name;
            // Add '/' suffix if it's a directory
            if (is_directory(dirblock.dir_entries[i].block_num)) {
                cout << "/";
            }
            cout << endl;
        }
    }
}

// create an empty data file
void FileSys::create(const char *name)
{
    // Check if name is too long
    if (strlen(name) > MAX_FNAME_SIZE) {
        cout << "ERROR: File name is too long" << endl;
        return;
    }
    
    // Check if file already exists
    if (find_file(name) != 0) {
        cout << "ERROR: File exists" << endl;
        return;
    }
    
    // Get a free block for the inode
    short inode_block = bfs.get_free_block();
    if (inode_block == 0) {
        cout << "ERROR: Disk is full" << endl;
        return;
    }
    
    // Read current directory to check if it's full
    struct dirblock_t curr_dirblock;
    bfs.read_block(curr_dir, (void *) &curr_dirblock);
    
    if (curr_dirblock.num_entries >= MAX_DIR_ENTRIES) {
        bfs.reclaim_block(inode_block);  // reclaim the block we allocated
        cout << "ERROR: Directory is full" << endl;
        return;
    }
    
    // Initialize the inode (empty file)
    struct inode_t inode;
    inode.magic = INODE_MAGIC_NUM;
    inode.size = 0;
    for (int i = 0; i < MAX_DATA_BLOCKS; i++) {
        inode.blocks[i] = 0;
    }
    
    // Write the inode
    bfs.write_block(inode_block, (void *) &inode);
    
    // Add entry to current directory
    add_to_directory(name, inode_block);
}

// append data to a data file
void FileSys::append(const char *name, const char *data)
{
    short inode_block = find_file(name);
    
    // Check if file exists
    if (inode_block == 0) {
        cout << "ERROR: File does not exist" << endl;
        return;
    }
    
    // Check if it's a data file (not a directory)
    if (is_directory(inode_block)) {
        cout << "ERROR: File is a directory" << endl;
        return;
    }
    
    // Read the inode
    struct inode_t inode;
    bfs.read_block(inode_block, (void *) &inode);
    
    int data_len = strlen(data);
    
    // Check if append would exceed maximum file size
    if (inode.size + data_len > MAX_FILE_SIZE) {
        cout << "ERROR: Append exceeds maximum file size" << endl;
        return;
    }
    
    int data_pos = 0;  // position in data string
    
    while (data_pos < data_len) {
        // Find the last data block or create one if needed
        int last_block_idx = -1;
        for (int i = 0; i < MAX_DATA_BLOCKS; i++) {
            if (inode.blocks[i] != 0) {
                last_block_idx = i;
            }
        }
        
        struct datablock_t datablock;
        short data_block_num;
        int bytes_in_last_block = 0;
        
        if (last_block_idx >= 0) {
            // There's an existing last block
            data_block_num = inode.blocks[last_block_idx];
            bfs.read_block(data_block_num, (void *) &datablock);
            
            // Calculate how many bytes are in the last block
            int total_full_blocks = last_block_idx;
            bytes_in_last_block = inode.size - (total_full_blocks * BLOCK_SIZE);
        }
        
        // If last block is full or no blocks exist, create a new one
        if (last_block_idx < 0 || bytes_in_last_block >= BLOCK_SIZE) {
            // Find next available slot in inode
            int next_slot = -1;
            for (int i = 0; i < MAX_DATA_BLOCKS; i++) {
                if (inode.blocks[i] == 0) {
                    next_slot = i;
                    break;
                }
            }
            
            if (next_slot == -1) {
                cout << "ERROR: Append exceeds maximum file size" << endl;
                return;
            }
            
            data_block_num = bfs.get_free_block();
            if (data_block_num == 0) {
                cout << "ERROR: Disk is full" << endl;
                return;
            }
            
            inode.blocks[next_slot] = data_block_num;
            
            // Initialize empty data block
            for (int i = 0; i < BLOCK_SIZE; i++) {
                datablock.data[i] = 0;
            }
            bytes_in_last_block = 0;
        }
        
        // Fill the current block
        int space_in_block = BLOCK_SIZE - bytes_in_last_block;
        int bytes_to_copy = min(space_in_block, data_len - data_pos);
        
        for (int i = 0; i < bytes_to_copy; i++) {
            datablock.data[bytes_in_last_block + i] = data[data_pos + i];
        }
        
        // Write the data block back
        bfs.write_block(data_block_num, (void *) &datablock);
        
        // Update counters
        data_pos += bytes_to_copy;
        inode.size += bytes_to_copy;
    }
    
    // Write the updated inode back
    bfs.write_block(inode_block, (void *) &inode);
}

// display the contents of a data file
void FileSys::cat(const char *name)
{
    short inode_block = find_file(name);
    
    // Check if file exists
    if (inode_block == 0) {
        cout << "ERROR: File does not exist" << endl;
        return;
    }
    
    // Check if it's a data file (not a directory)
    if (is_directory(inode_block)) {
        cout << "ERROR: File is a directory" << endl;
        return;
    }
    
    // Read the inode
    struct inode_t inode;
    bfs.read_block(inode_block, (void *) &inode);
    
    // Display all data in the file
    int bytes_printed = 0;
    for (int i = 0; i < MAX_DATA_BLOCKS && inode.blocks[i] != 0; i++) {
        struct datablock_t datablock;
        bfs.read_block(inode.blocks[i], (void *) &datablock);
        
        int bytes_in_this_block = min(BLOCK_SIZE, (int)(inode.size - bytes_printed));
        for (int j = 0; j < bytes_in_this_block; j++) {
            cout << datablock.data[j];
        }
        bytes_printed += bytes_in_this_block;
    }
    cout << endl;
}

// display the last N bytes of the file
void FileSys::tail(const char *name, unsigned int n)
{
    short inode_block = find_file(name);
    
    // Check if file exists
    if (inode_block == 0) {
        cout << "ERROR: File does not exist" << endl;
        return;
    }
    
    // Check if it's a data file (not a directory)
    if (is_directory(inode_block)) {
        cout << "ERROR: File is a directory" << endl;
        return;
    }
    
    // Read the inode
    struct inode_t inode;
    bfs.read_block(inode_block, (void *) &inode);
    
    // If n >= file size, print the whole file
    if (n >= inode.size) {
        cat(name);
        return;
    }
    
    // Calculate starting position
    unsigned int start_pos = inode.size - n;
    unsigned int bytes_printed = 0;
    unsigned int current_pos = 0;
    
    // Find and print the last n bytes
    for (int i = 0; i < MAX_DATA_BLOCKS && inode.blocks[i] != 0; i++) {
        struct datablock_t datablock;
        bfs.read_block(inode.blocks[i], (void *) &datablock);
        
        int bytes_in_this_block = min(BLOCK_SIZE, (int)(inode.size - current_pos));
        
        for (int j = 0; j < bytes_in_this_block; j++) {
            if (current_pos >= start_pos) {
                cout << datablock.data[j];
                bytes_printed++;
            }
            current_pos++;
        }
    }
    cout << endl;
}

// delete a data file
void FileSys::rm(const char *name)
{
    short inode_block = find_file(name);
    
    // Check if file exists
    if (inode_block == 0) {
        cout << "ERROR: File does not exist" << endl;
        return;
    }
    
    // Check if it's a data file (not a directory)
    if (is_directory(inode_block)) {
        cout << "ERROR: File is a directory" << endl;
        return;
    }
    
    // Read the inode to get data blocks
    struct inode_t inode;
    bfs.read_block(inode_block, (void *) &inode);
    
    // Reclaim all data blocks
    for (int i = 0; i < MAX_DATA_BLOCKS; i++) {
        if (inode.blocks[i] != 0) {
            bfs.reclaim_block(inode.blocks[i]);
        }
    }
    
    // Remove from directory and reclaim inode block
    remove_from_directory(name);
    bfs.reclaim_block(inode_block);
}

// display stats about file or directory
void FileSys::stat(const char *name)
{
    short block_num = find_file(name);
    
    // Check if file exists
    if (block_num == 0) {
        cout << "ERROR: File does not exist" << endl;
        return;
    }
    
    if (is_directory(block_num)) {
        // Display directory stats
        cout << "Directory name: " << name << "/" << endl;
        cout << "Directory block: " << block_num << endl;
    } else {
        // Display file stats
        struct inode_t inode;
        bfs.read_block(block_num, (void *) &inode);
        
        cout << "Inode block: " << block_num << endl;
        cout << "Bytes in file: " << inode.size << endl;
        cout << "Number of blocks: " << count_file_blocks(block_num) << endl;
        
        // Find first data block
        short first_block = 0;
        for (int i = 0; i < MAX_DATA_BLOCKS; i++) {
            if (inode.blocks[i] != 0) {
                first_block = inode.blocks[i];
                break;
            }
        }
        cout << "First block: " << first_block << endl;
    }
}

// HELPER FUNCTIONS

// Helper function to check if a block is a directory
bool FileSys::is_directory(short block_num)
{
    struct dirblock_t block;
    bfs.read_block(block_num, (void *) &block);
    return block.magic == DIR_MAGIC_NUM;
}

// Helper function to find a file/directory in current directory
// Returns block number if found, 0 if not found
short FileSys::find_file(const char *name)
{
    struct dirblock_t dirblock;
    bfs.read_block(curr_dir, (void *) &dirblock);
    
    for (unsigned int i = 0; i < dirblock.num_entries; i++) {
        if (dirblock.dir_entries[i].block_num != 0 && 
            strcmp(dirblock.dir_entries[i].name, name) == 0) {
            return dirblock.dir_entries[i].block_num;
        }
    }
    return 0;  // not found
}

// Helper function to add a file entry to current directory
// Returns true if successful, false if directory is full
bool FileSys::add_to_directory(const char *name, short block_num)
{
    struct dirblock_t dirblock;
    bfs.read_block(curr_dir, (void *) &dirblock);
    
    // Find an empty slot
    for (int i = 0; i < MAX_DIR_ENTRIES; i++) {
        if (dirblock.dir_entries[i].block_num == 0) {
            strcpy(dirblock.dir_entries[i].name, name);
            dirblock.dir_entries[i].block_num = block_num;
            dirblock.num_entries++;
            bfs.write_block(curr_dir, (void *) &dirblock);
            return true;
        }
    }
    return false;  // directory is full
}

// Helper function to remove a file entry from current directory
void FileSys::remove_from_directory(const char *name)
{
    struct dirblock_t dirblock;
    bfs.read_block(curr_dir, (void *) &dirblock);
    
    // Find the entry to remove
    int remove_index = -1;
    for (int i = 0; i < MAX_DIR_ENTRIES; i++) {
        if (dirblock.dir_entries[i].block_num != 0 && 
            strcmp(dirblock.dir_entries[i].name, name) == 0) {
            remove_index = i;
            break;
        }
    }
    
    if (remove_index == -1) return;  // not found
    
    // Shift all entries after the removed one to the left
    for (int i = remove_index; i < MAX_DIR_ENTRIES - 1; i++) {
        dirblock.dir_entries[i] = dirblock.dir_entries[i + 1];
    }
    
    // Clear the last entry
    dirblock.dir_entries[MAX_DIR_ENTRIES - 1].block_num = 0;
    dirblock.dir_entries[MAX_DIR_ENTRIES - 1].name[0] = '\0';
    
    // Decrement count
    dirblock.num_entries--;
    
    // Write back to disk
    bfs.write_block(curr_dir, (void *) &dirblock);
}

// Helper function to check if directory is empty
bool FileSys::is_directory_empty(short block_num)
{
    struct dirblock_t dirblock;
    bfs.read_block(block_num, (void *) &dirblock);
    return dirblock.num_entries == 0;
}

// Helper function to count blocks used by a file
int FileSys::count_file_blocks(short inode_block)
{
    struct inode_t inode;
    bfs.read_block(inode_block, (void *) &inode);
    
    int count = 1;  // count the inode block itself
    
    // Count data blocks
    for (int i = 0; i < MAX_DATA_BLOCKS; i++) {
        if (inode.blocks[i] != 0) {
            count++;
        }
    }
    
    return count;
}