#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "edit.h"

static uint32_t read_synchsafe(const unsigned char b[4])
{
    return ((uint32_t)(b[0] & 0x7F) << 21) |
           ((uint32_t)(b[1] & 0x7F) << 14) |
           ((uint32_t)(b[2] & 0x7F) << 7)  |
           ((uint32_t)(b[3] & 0x7F));
}

static void write_synchsafe(unsigned char b[4], uint32_t val)
{
    b[0] = (val >> 21) & 0x7F;
    b[1] = (val >> 14) & 0x7F;
    b[2] = (val >> 7)  & 0x7F;
    b[3] = val & 0x7F;
}

static uint32_t read_big_endian(const unsigned char b[4])
{
    return ((uint32_t)b[0] << 24) |
           ((uint32_t)b[1] << 16) |
           ((uint32_t)b[2] << 8)  |
           ((uint32_t)b[3]);
}

static void write_big_endian(unsigned char b[4], uint32_t val)
{
    b[0] = (val >> 24) & 0xFF;
    b[1] = (val >> 16) & 0xFF;
    b[2] = (val >> 8)  & 0xFF;
    b[3] = val & 0xFF;
}

int edit_tag(const char *filename, const char *target_id, const char *new_value)
{
    FILE *src = fopen(filename, "rb");
    if (src == NULL)
    {
        printf("ERROR: Unable to open file '%s'\n", filename);
        return 1;
    }

    unsigned char header[10];
    if (fread(header, 1, 10, src) != 10 ||
        header[0] != 'I' || header[1] != 'D' || header[2] != '3')
    {
        printf("ERROR: Valid ID3v2 tag not found in '%s'\n", filename);
        fclose(src);
        return 1;
    }

    FILE *dst = fopen("temp.mp3", "wb");
    if (dst == NULL)
    {
        printf("ERROR: Unable to create temporary file\n");
        fclose(src);
        return 1;
    }

    int major_version = header[3];
    uint32_t old_tag_size = read_synchsafe(header + 6);
    int64_t size_diff = 0;
    int found = 0;

    fwrite(header, 1, 10, dst);

    uint32_t bytes_read = 0;
    while (bytes_read + 10 <= old_tag_size)
    {
        unsigned char frame_hdr[10];
        if (fread(frame_hdr, 1, 10, src) != 10)
            break;

        if (frame_hdr[0] == 0 && frame_hdr[1] == 0 &&
            frame_hdr[2] == 0 && frame_hdr[3] == 0)
        {
            fwrite(frame_hdr, 1, 10, dst);
            bytes_read += 10;
            break;
        }

        char frame_id[5];
        memcpy(frame_id, frame_hdr, 4);
        frame_id[4] = '\0';

        uint32_t old_frame_size = (major_version == 4)
                                      ? read_synchsafe(frame_hdr + 4)
                                      : read_big_endian(frame_hdr + 4);

        unsigned char *data = malloc(old_frame_size);
        if (data == NULL || fread(data, 1, old_frame_size, src) != old_frame_size)
        {
            free(data);
            printf("ERROR: Failed reading frame '%s'\n", frame_id);
            fclose(src);
            fclose(dst);
            remove("temp.mp3");
            return 1;
        }

        if (strcmp(frame_id, target_id) == 0 && !found)
        {
            size_t val_len = strlen(new_value);
            int is_comm = (strcmp(target_id, "COMM") == 0);
            uint32_t new_frame_size = (uint32_t)(val_len + (is_comm ? 5 : 1));

            unsigned char new_hdr[10];
            memcpy(new_hdr, frame_id, 4);
            if (major_version == 4)
                write_synchsafe(new_hdr + 4, new_frame_size);
            else
                write_big_endian(new_hdr + 4, new_frame_size);
            new_hdr[8] = 0;
            new_hdr[9] = 0;

            fwrite(new_hdr, 1, 10, dst);

            if (is_comm)
            {
                unsigned char comm_prefix[5] = {0x00, 'e', 'n', 'g', 0x00};
                fwrite(comm_prefix, 1, 5, dst);
            }
            else
            {
                unsigned char encoding = 0x00;
                fwrite(&encoding, 1, 1, dst);
            }
            fwrite(new_value, 1, val_len, dst);

            size_diff = (int64_t)new_frame_size - (int64_t)old_frame_size;
            found = 1;
        }
        else
        {
            fwrite(frame_hdr, 1, 10, dst);
            fwrite(data, 1, old_frame_size, dst);
        }

        free(data);
        bytes_read += 10 + old_frame_size;
    }

    if (!found)
    {
        printf("ERROR: Frame '%s' not found in '%s'\n", target_id, filename);
        fclose(src);
        fclose(dst);
        remove("temp.mp3");
        return 1;
    }

    unsigned char buffer[4096];
    size_t n;
    while ((n = fread(buffer, 1, sizeof(buffer), src)) > 0)
    {
        fwrite(buffer, 1, n, dst);
    }

    uint32_t new_tag_size = (uint32_t)((int64_t)old_tag_size + size_diff);
    unsigned char new_size_bytes[4];
    write_synchsafe(new_size_bytes, new_tag_size);

    fseek(dst, 6, SEEK_SET);
    fwrite(new_size_bytes, 1, 4, dst);

    fclose(src);
    fclose(dst);

    remove(filename);
    rename("temp.mp3", filename);

    printf("Successfully updated %s to \"%s\"\n", target_id, new_value);
    return 0;
}