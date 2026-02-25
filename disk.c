#include "disk.h"
#include <stdlib.h>

static FILE *disk = NULL;

int disk_open(const char *filename)
{
    disk = fopen(filename, "r+b");
    if (!disk)
    {
        disk = fopen(filename, "w+b");
        if (!disk)
            return -1;

        // Expand file to full size (simulate raw disk)
        fseek(disk, BLOCK_SIZE * TOTAL_BLOCKS - 1, SEEK_SET);
        fputc('\0', disk);
        fflush(disk);
    }
    return 0;
}

void disk_close()
{
    if (disk)
        fclose(disk);
}

int read_block(int block_num, void *buffer)
{
    if (block_num < 0 || block_num >= TOTAL_BLOCKS)
        return -1;

    fseek(disk, block_num * BLOCK_SIZE, SEEK_SET);
    return fread(buffer, BLOCK_SIZE, 1, disk);
}

int write_block(int block_num, void *buffer)
{
    if (block_num < 0 || block_num >= TOTAL_BLOCKS)
        return -1;

    fseek(disk, block_num * BLOCK_SIZE, SEEK_SET);
    int result = fwrite(buffer, BLOCK_SIZE, 1, disk);
    fflush(disk);
    return result;
}