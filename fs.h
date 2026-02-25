#ifndef FS_H
#define FS_H

#include <stddef.h>

#define TOTAL_INODES 128
#define MAGIC_NUMBER 0xF0F03410u
#define DIRECT_PTRS 12

/* ---------------- Superblock ---------------- */

typedef struct
{
    int magic;
    int total_blocks;
    int total_inodes;
    int free_blocks;
    int free_inodes;
    int inode_table_start;
    int data_block_start;
} superblock_t;

/* ---------------- Inode ---------------- */

typedef struct
{
    int size;
    int is_directory;
    int direct[DIRECT_PTRS];
    int indirect;
} inode_t;

/* ---------------- Core Filesystem Interface ---------------- */

void fs_format(void);
int fs_mount(void);

/* ---------------- Inode Helpers ---------------- */

void read_inode(int inode_num, inode_t *inode);
void write_inode(int inode_num, inode_t *inode);

/* ---------------- Allocation ---------------- */

int allocate_inode(void);
int allocate_block(void);

/* ---------------- File Operations ---------------- */

int fs_create(const char *name);
void fs_ls(void);
int fs_delete(const char *name);
void fs_stats(void);

/* ---------------- File I/O ---------------- */

int fs_write(int inode_num, const void *buffer, int size);
int fs_read(int inode_num, void *buffer, int size);

int fs_write_by_name(const char *name, const void *buffer, int size);
int fs_read_by_name(const char *name, void *buffer, int size);

/* ---------------- Lookups ---------------- */

int find_inode_by_name(const char *name);

#endif