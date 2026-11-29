/**

| Name - ASHISH B S (26015_070)

|

| Date - 08/10/2026 to 16/10/2026

|

| Description:

|

| The MP3 Tag Reader and Editor is a command-line C project developed

| to view and modify ID3v2 metadata tags embedded in MP3 audio files.

| The project provides separate viewing and editing operations using

| command-line arguments. During viewing, the program validates the

| 10-byte ID3v2 header, extracts the version and synchsafe tag size,

| and parses individual metadata frames such as Title, Artist, Album,

| Year, Genre, Comment, and Album Art. During editing, the program

| locates the target frame, updates its content and frame size,

| recalculates the overall ID3v2 tag size, and writes the updated

| metadata along with the original audio stream to a temporary file

| before replacing the source file safely. The project uses C binary

| file handling, bitwise operations, dynamic memory allocation,

| strings, and modular header/source file design.

|

| Key Features:

|

| -> Provides both tag viewing (-v) and tag editing (-e) operations.

|

| -> Displays a detailed usage guide using the --help option.

|

| -> Validates command-line arguments for viewing, editing, and help.

|

| -> Verifies the presence of a valid "ID3" header in the MP3 file.

|

| -> Supports both ID3v2.3 (big-endian frame sizes) and ID3v2.4

|    (synchsafe frame sizes) formats.

|

| -> Extracts and displays Title (TIT2), Artist (TPE1), Album (TALB),

|    Year (TYER/TDRC), Genre (TCON), Comment (COMM), and Album Art

|    (APIC) presence.

|

| -> Handles multiple text encodings including ISO-8859-1, UTF-8,

|    and UTF-16 safely.

|

| -> Allows modifying Title (-t), Artist (-a), Album (-A), Year (-y),

|    Genre (-m), and Comment (-c) tags from the command line.

|

| -> Uses bitwise operations to read and write 32-bit big-endian

|    and 28-bit synchsafe integers.

|

| -> Uses a temporary file (temp.mp3) during editing to prevent

|    corruption of the original MP3 file.

|

| -> Dynamically updates both the modified frame size and the

|    overall ID3v2 header tag size to support values of any length.

|

| -> Preserves all remaining metadata frames, padding, and the

|    original MP3 audio stream intact.

|

| -> Uses binary file handling functions such as fopen(), fread(),

|    fwrite(), fseek(), fclose(), remove(), and rename().

|

| -> Uses dynamic memory allocation (malloc() and free()) to handle

|    variable-length frame data.

|

| -> Structured modularly across separate header (.h) and source (.c)

|    files (main.c, view.c, edit.c, view.h, edit.h).

|
*/



#include <stdio.h>
#include <string.h>
#include "view.h"
#include "edit.h"

static void print_usage(const char *prog)
{
    printf("USAGE:\n");
    printf("  View : %s -v <mp3_filename>\n", prog);
    printf("  Edit : %s -e -t/-a/-A/-y/-m/-c \"<new_value>\" <mp3_filename>\n", prog);
    printf("  Help : %s --help\n", prog);
    printf("\nOPTIONS:\n");
    printf("  -t   Modify Title\n");
    printf("  -a   Modify Artist\n");
    printf("  -A   Modify Album\n");
    printf("  -y   Modify Year\n");
    printf("  -m   Modify Genre (Content)\n");
    printf("  -c   Modify Comment\n");
}

static const char *flag_to_frame_id(const char *flag)
{
    if (strcmp(flag, "-t") == 0) return "TIT2";
    if (strcmp(flag, "-a") == 0) return "TPE1";
    if (strcmp(flag, "-A") == 0) return "TALB";
    if (strcmp(flag, "-y") == 0) return "TYER";
    if (strcmp(flag, "-m") == 0) return "TCON";
    if (strcmp(flag, "-c") == 0) return "COMM";
    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("ERROR: Insufficient arguments.\n");
        print_usage(argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "--help") == 0)
    {
        print_usage(argv[0]);
        return 0;
    }

    if (strcmp(argv[1], "-v") == 0)
    {
        if (argc != 3)
        {
            printf("ERROR: Invalid arguments for -v.\n");
            print_usage(argv[0]);
            return 1;
        }
        view_tags(argv[2]);
        return 0;
    }

    if (strcmp(argv[1], "-e") == 0)
    {
        if (argc != 5)
        {
            printf("ERROR: Invalid arguments for -e.\n");
            print_usage(argv[0]);
            return 1;
        }

        const char *frame_id = flag_to_frame_id(argv[2]);
        if (frame_id == NULL)
        {
            printf("ERROR: Unknown edit option '%s'.\n", argv[2]);
            print_usage(argv[0]);
            return 1;
        }

        return edit_tag(argv[4], frame_id, argv[3]);
    }

    printf("ERROR: Unknown option '%s'.\n", argv[1]);
    print_usage(argv[0]);
    return 1;
}