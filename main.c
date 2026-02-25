#include <stdio.h>
#include <string.h>
#include "disk.h"
#include "fs.h"
/*
 * MiniFS Shell
 * Lightweight command interface for the MiniFS filesystem.
 */
int main()
{
    /* Start simulated disk */
    if (disk_open("disk.img") != 0)
    {
        printf("Disk open failed.\n");
        return 1;
    }

    printf("MiniFS Shell\n");
    printf("Type 'help' for commands.\n");

    char input[256];

    while (1)
    {
        printf("fs> ");

        if (!fgets(input, sizeof(input), stdin))
            break;

        input[strcspn(input, "\n")] = 0;

        if (strcmp(input, "exit") == 0)
        {
            break;
        }

        else if (strcmp(input, "format") == 0)
        {
            fs_format();
        }

        else if (strcmp(input, "mount") == 0)
        {
            fs_mount();
        }

        else if (strcmp(input, "ls") == 0)
        {
            fs_ls();
        }

        else if (strncmp(input, "create ", 7) == 0)
        {
            fs_create(input + 7);
        }

        else if (strncmp(input, "rm ", 3) == 0)
        {
            fs_delete(input + 3);
        }

        else if (strncmp(input, "write ", 6) == 0)
        {
            char *args = input + 6;
            char *space = strchr(args, ' ');

            if (!space)
            {
                printf("Usage: write <name> <data>\n");
                continue;
            }

            *space = '\0';
            char *name = args;
            char *data = space + 1;

            int result = fs_write_by_name(name, data, strlen(data));

            if (result < 0)
                printf("Write failed.\n");
            else
                printf("Write successful.\n");
        }

        else if (strncmp(input, "read ", 5) == 0)
        {
            char *name = input + 5;

            char buffer[BLOCK_SIZE];

            int bytes = fs_read_by_name(name, buffer, BLOCK_SIZE);

            if (bytes > 0)
            {
                buffer[bytes] = '\0';
                printf("%s\n", buffer);
            }
            else
            {
                printf("Read failed.\n");
            }
        }

        else if (strcmp(input, "stats") == 0)
        {
            fs_stats();
        }

        else if (strcmp(input, "help") == 0)
        {
            printf("Commands:\n");
            printf("  format\n");
            printf("  mount\n");
            printf("  create <name>\n");
            printf("  write <name> <data>\n");
            printf("  read <name>\n");
            printf("  rm <name>\n");
            printf("  ls\n");
            printf("  exit\n");
            printf("  stats\n");
        }

        else if (strncmp(input, "touch ", 6) == 0)
        {
            fs_create(input + 6);
        }

        else if (strncmp(input, "cat ", 4) == 0)
        {
            char *name = input + 4;

            char buffer[BLOCK_SIZE];
            int bytes = fs_read_by_name(name, buffer, BLOCK_SIZE);

            if (bytes > 0)
            {
                buffer[bytes] = '\0';
                printf("%s\n", buffer);
            }
            else
            {
                printf("Read failed.\n");
            }
        }
        else
        {
            printf("Unknown command.\n");
        }
    }

    disk_close();
    return 0;
}