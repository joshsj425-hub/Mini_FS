#ifndef DISK_H
#define DISK_H

#include <stdio.h>

#define BLOCK_SIZE 4096
#define TOTAL_BLOCKS 1024

int disk_open(const char *filename);
void disk_close();
int read_block(int block_num, void *buffer);
int write_block(int block_num, void *buffer);

#endif