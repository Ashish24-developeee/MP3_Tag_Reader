#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "view.h"

static uint32_t read_synchsafe(const unsigned char b[4])
{
    return ((uint32_t)(b[0] & 0x7F) << 21) |
           ((uint32_t)(b[1] & 0x7F) << 14) |
           ((uint32_t)(b[2] & 0x7F) << 7)  |
           ((uint32_t)(b[3] & 0x7F));
}

static uint32_t read_big_endian(const unsigned char b[4])
{
    return ((uint32_t)b[0] << 24) |
           ((uint32_t)b[1] << 16) |
           ((uint32_t)b[2] << 8)  |
           ((uint32_t)b[3]);
}

/* Prints ISO-8859-1 (0), UTF-16 (1/2), and UTF-8 (3) text frames safely */
static void print_text_frame(const unsigned char *data, uint32_t size)
{
    if (size <= 1)
    {
        printf("(empty)\n");
        return;
    }

    unsigned char encoding = data[0];
    if (encoding == 0 || encoding == 3)
    {
        fwrite(data + 1, 1, size - 1, stdout);
        printf("\n");
    }
    else if (encoding == 1 || encoding == 2)
    {
        uint32_t i = 1;
        if (size >= 3 && ((data[1] == 0xFF && data[2] == 0xFE) ||
                          (data[1] == 0xFE && data[2] == 0xFF)))
        {
            i = 3; // skip UTF-16 BOM
        }
        for (; i < size; i++)
        {
            if (data[i] != '\0')
                putchar(data[i]);
        }
        printf("\n");
    }
    else
    {
        printf("(unsupported encoding %u)\n", encoding);
    }
}

void view_tags(const char *filename)
{
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL)
    {
        printf("ERROR: Unable to open file '%s'\n", filename);
        return;
    }

    unsigned char header[10];
    if (fread(header, 1, 10, fp) != 10)
    {
        printf("ERROR: Failed to read ID3 header\n");
        fclose(fp);
        return;
    }

    if (header[0] != 'I' || header[1] != 'D' || header[2] != '3')
    {
        printf("ERROR: ID3v2 tag not found\n");
        fclose(fp);
        return;
    }

    int major_version = header[3];
    uint32_t tag_size = read_synchsafe(header + 6);

    printf("\nID3 Version : 2.%d.%d\n", major_version, header[4]);
    printf("Tag Size    : %u bytes\n", tag_size);
    printf("-------------------------------------\n");

    uint32_t bytes_read = 0;
    while (bytes_read + 10 <= tag_size)
    {
        unsigned char frame_hdr[10];
        if (fread(frame_hdr, 1, 10, fp) != 10)
            break;

        // Padding reached
        if (frame_hdr[0] == 0 && frame_hdr[1] == 0 &&
            frame_hdr[2] == 0 && frame_hdr[3] == 0)
            break;

        char frame_id[5];
        memcpy(frame_id, frame_hdr, 4);
        frame_id[4] = '\0';

        uint32_t frame_size = (major_version == 4)
                                  ? read_synchsafe(frame_hdr + 4)
                                  : read_big_endian(frame_hdr + 4);

        if (frame_size == 0 || bytes_read + 10 + frame_size > tag_size)
            break;

        unsigned char *data = malloc(frame_size + 1);
        if (data == NULL)
        {
            printf("ERROR: Memory allocation failed\n");
            break;
        }

        if (fread(data, 1, frame_size, fp) != frame_size)
        {
            free(data);
            break;
        }
        data[frame_size] = '\0';

        if (strcmp(frame_id, "TIT2") == 0)
        {
            printf("Title    : ");
            print_text_frame(data, frame_size);
        }
        else if (strcmp(frame_id, "TPE1") == 0)
        {
            printf("Artist   : ");
            print_text_frame(data, frame_size);
        }
        else if (strcmp(frame_id, "TALB") == 0)
        {
            printf("Album    : ");
            print_text_frame(data, frame_size);
        }
        else if (strcmp(frame_id, "TYER") == 0 || strcmp(frame_id, "TDRC") == 0)
        {
            printf("Year     : ");
            print_text_frame(data, frame_size);
        }
        else if (strcmp(frame_id, "TCON") == 0)
        {
            printf("Genre    : ");
            print_text_frame(data, frame_size);
        }
        else if (strcmp(frame_id, "COMM") == 0 && frame_size > 4)
        {
            uint32_t pos = 4; // skip encoding (1) + language (3)
            while (pos < frame_size && data[pos] != '\0')
                pos++;
            pos++; // skip null terminator of short description
            printf("Comment  : ");
            if (pos < frame_size)
            {
                fwrite(data + pos, 1, frame_size - pos, stdout);
                printf("\n");
            }
            else
            {
                printf("(empty)\n");
            }
        }
        else if (strcmp(frame_id, "APIC") == 0)
        {
            printf("Album Art: Present (%u bytes)\n", frame_size);
        }

        free(data);
        bytes_read += 10 + frame_size;
    }

    fclose(fp);
}