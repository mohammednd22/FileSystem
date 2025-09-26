// Computing Systems: File System
// Implements the file system commands that are available to the shell.

#ifndef FILESYS_H
#define FILESYS_H

#include "BasicFileSys.h"

class FileSys {
  
  public:
    // mounts the file system
    void mount();

    // unmounts the file system
    void unmount();

    // make a directory
    void mkdir(const char *name);

    // switch to a directory
    void cd(const char *name);
    
    // switch to home directory
    void home();
    
    // remove a directory
    void rmdir(const char *name);

    // list the contents of current directory
    void ls();

    // create an empty data file
    void create(const char *name);

    // append data to a data file
    void append(const char *name, const char *data);

    // display the contents of a data file
    void cat(const char *name);

    // display the last N bytes of the file
    void tail(const char *name, unsigned int n);

    // delete a data file
    void rm(const char *name);

    // display stats about file or directory
    void stat(const char *name);

  private:
    BasicFileSys bfs;	// basic file system
    short curr_dir;	// current directory

    // Additional private variables and Helper functions - if desired

    // Helper function to check if a block is a directory
    bool is_directory(short block_num);
    
    // Helper function to find a file/directory in current directory
    // Returns block number if found, 0 if not found
    short find_file(const char *name);
    
    // Helper function to add a file entry to current directory
    // Returns true if successful, false if directory is full
    bool add_to_directory(const char *name, short block_num);
    
    // Helper function to remove a file entry from current directory
    void remove_from_directory(const char *name);
    
    // Helper function to check if directory is empty
    bool is_directory_empty(short block_num);
    
    // Helper function to count blocks used by a file
    int count_file_blocks(short inode_block);
};

#endif 
