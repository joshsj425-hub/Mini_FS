#include <stdio.h>
#include <string.h>
#include "disk.h"
#include "fs.h"

/* Constants */

#define INODE_BITMAP_BLOCK 1
#define BLOCK_BITMAP_BLOCK 2
#define INODE_TABLE_BLOCK 3
#define DATA_BLOCK_START 5

/* Directory Entry */

typedef struct
{
    int inode_num;
    char name[32];
} dir_entry_t;

/* Formatting */

void fs_format()
{
    superblock_t sb;

    sb.magic = MAGIC_NUMBER;
    sb.total_blocks = TOTAL_BLOCKS;
    sb.total_inodes = TOTAL_INODES;
    sb.inode_table_start = INODE_TABLE_BLOCK;
    sb.data_block_start = DATA_BLOCK_START;
    sb.free_inodes = TOTAL_INODES - 1;
    sb.free_blocks = TOTAL_BLOCKS - DATA_BLOCK_START - 1;

    char block[BLOCK_SIZE];
    memset(block, 0, BLOCK_SIZE);

    memcpy(block, &sb, sizeof(sb));
    write_block(0, block);

    /* inode bitmap */
    memset(block, 0, BLOCK_SIZE);
    block[0] |= 1 << 0;
    write_block(INODE_BITMAP_BLOCK, block);

    /* block bitmap */
    memset(block, 0, BLOCK_SIZE);
    block[0] |= 1 << 0;
    write_block(BLOCK_BITMAP_BLOCK, block);

    /* root inode */
    inode_t root;
    memset(&root, 0, sizeof(inode_t));
    root.is_directory = 1;
    root.direct[0] = DATA_BLOCK_START;

    memset(block, 0, BLOCK_SIZE);
    memcpy(block, &root, sizeof(inode_t));
    write_block(INODE_TABLE_BLOCK, block);

    printf("Filesystem formatted.\n");
}

/* Mount */

int fs_mount()
{
    char block[BLOCK_SIZE];
    read_block(0, block);

    superblock_t *sb = (superblock_t *)block;

    if (sb->magic != MAGIC_NUMBER)
    {
        printf("Invalid filesystem.\n");
        return -1;
    }

    printf("Filesystem mounted.\n");
    return 0;
}

/* Inode Helpers */

void read_inode(int inode_num, inode_t *inode)
{
    char block[BLOCK_SIZE];
    read_block(INODE_TABLE_BLOCK, block);

    memcpy(inode,
           block + inode_num * sizeof(inode_t),
           sizeof(inode_t));
}

void write_inode(int inode_num, inode_t *inode)
{
    char block[BLOCK_SIZE];
    read_block(INODE_TABLE_BLOCK, block);

    memcpy(block + inode_num * sizeof(inode_t),
           inode,
           sizeof(inode_t));

    write_block(INODE_TABLE_BLOCK, block);
}

/* Allocation */

int allocate_inode()
{
    char block[BLOCK_SIZE];
    read_block(INODE_BITMAP_BLOCK, block);

    for (int i = 0; i < TOTAL_INODES; i++)
    {
        int byte = i / 8;
        int bit = i % 8;

        if (!(block[byte] & (1 << bit)))
        {
            block[byte] |= (1 << bit);
            write_block(INODE_BITMAP_BLOCK, block);
            return i;
        }
    }

    return -1;
}

int allocate_block()
{
    char block[BLOCK_SIZE];
    read_block(BLOCK_BITMAP_BLOCK, block);

    for (int i = DATA_BLOCK_START; i < TOTAL_BLOCKS; i++)
    {
        int relative = i - DATA_BLOCK_START;
        int byte = relative / 8;
        int bit = relative % 8;

        if (!(block[byte] & (1 << bit)))
        {
            block[byte] |= (1 << bit);
            write_block(BLOCK_BITMAP_BLOCK, block);
            return i;
        }
    }

    return -1;
}

/* Find Using Name */

int find_inode_by_name(const char *name)
{
    char block[BLOCK_SIZE];
    read_block(DATA_BLOCK_START, block);

    dir_entry_t *entries = (dir_entry_t *)block;
    int entries_per_block = BLOCK_SIZE / sizeof(dir_entry_t);

    for (int i = 0; i < entries_per_block; i++)
    {
        if (entries[i].inode_num != 0 &&
            strcmp(entries[i].name, name) == 0)
        {
            return entries[i].inode_num;
        }
    }

    return -1;
}

/* Creation */

int fs_create(const char *name)
{
    char block[BLOCK_SIZE];
    read_block(DATA_BLOCK_START, block);

    dir_entry_t *entries = (dir_entry_t *)block;
    int entries_per_block = BLOCK_SIZE / sizeof(dir_entry_t);

    for (int i = 0; i < entries_per_block; i++)
    {
        if (entries[i].inode_num != 0 &&
            strcmp(entries[i].name, name) == 0)
        {
            return -1;
        }
    }

    int empty = -1;
    for (int i = 0; i < entries_per_block; i++)
    {
        if (entries[i].inode_num == 0)
        {
            empty = i;
            break;
        }
    }

    if (empty == -1)
        return -1;

    int inode_num = allocate_inode();
    if (inode_num < 0)
        return -1;

    inode_t inode;
    memset(&inode, 0, sizeof(inode));
    inode.is_directory = 0;

    write_inode(inode_num, &inode);

    entries[empty].inode_num = inode_num;
    strncpy(entries[empty].name, name, 31);
    entries[empty].name[31] = '\0';

    write_block(DATA_BLOCK_START, block);

    return 0;
}

/* Read / Write */

int fs_write(int inode_num, const void *buffer, int size)
{
    inode_t inode;
    read_inode(inode_num, &inode);

    int block_num = allocate_block();
    if (block_num < 0)
        return -1;

    inode.direct[0] = block_num;
    inode.size = size;

    write_block(block_num, (void *)buffer);
    write_inode(inode_num, &inode);

    return size;
}

int fs_read(int inode_num, void *buffer, int size)
{
    inode_t inode;
    read_inode(inode_num, &inode);

    if (inode.direct[0] == 0)
        return -1;

    read_block(inode.direct[0], buffer);

    return inode.size;
}

int fs_write_by_name(const char *name, const void *buffer, int size)
{
    int inode_num = find_inode_by_name(name);
    if (inode_num < 0)
        return -1;

    return fs_write(inode_num, buffer, size);
}

int fs_read_by_name(const char *name, void *buffer, int size)
{
    int inode_num = find_inode_by_name(name);
    if (inode_num < 0)
        return -1;

    return fs_read(inode_num, buffer, size);
}

/* Ls Operation */

void fs_ls()
{
    char block[BLOCK_SIZE];
    read_block(DATA_BLOCK_START, block);

    dir_entry_t *entries = (dir_entry_t *)block;
    int entries_per_block = BLOCK_SIZE / sizeof(dir_entry_t);

    printf("Directory:\n");

    for (int i = 0; i < entries_per_block; i++)
    {
        if (entries[i].inode_num != 0)
        {
            printf("  %s (inode %d)\n",
                   entries[i].name,
                   entries[i].inode_num);
        }
    }
}

/* Delete */

int fs_delete(const char *name)
{
    char block[BLOCK_SIZE];
    read_block(DATA_BLOCK_START, block);

    dir_entry_t *entries = (dir_entry_t *)block;
    int entries_per_block = BLOCK_SIZE / sizeof(dir_entry_t);

    int inode_num = -1;

    for (int i = 0; i < entries_per_block; i++)
    {
        if (entries[i].inode_num != 0 &&
            strcmp(entries[i].name, name) == 0)
        {
            inode_num = entries[i].inode_num;
            entries[i].inode_num = 0;
            memset(entries[i].name, 0, 32);
            break;
        }
    }

    if (inode_num < 0)
        return -1;

    write_block(DATA_BLOCK_START, block);

    return 0;
}

/* Stats */

void fs_stats()
{
    char block[BLOCK_SIZE];
    read_block(0, block);

    superblock_t *sb = (superblock_t *)block;

    printf("Total blocks: %d\n", sb->total_blocks);
    printf("Total inodes: %d\n", sb->total_inodes);
    printf("Free inodes: %d\n", sb->free_inodes);
    printf("Free blocks: %d\n", sb->free_blocks);
}