// Include declarations required for MP3 file operations.
#include "mp3.h"

/*
 * Open MP3 file in read-only binary mode.
 */
// Open an MP3 file in binary read mode.
FILE *open_mp3_file(const char *filename)
{
    FILE *fp;

    // Open the specified MP3 file for reading.
    fp = fopen(filename, "rb");

    if (fp == NULL)
    {
        printf("ERROR: Unable to open file '%s'.\n", filename);
        return NULL;
    }
    return fp;
}

// Validate whether the file contains an ID3v2.4 tag.
// Validate the ID3 header of the MP3 file.
int validate_mp3_file(const char *filename)
{
    FILE *fp;
    // Store the 10-byte ID3 header.
    unsigned char header[10];

    // Open the specified MP3 file for reading.
    fp = fopen(filename, "rb");

    if (fp == NULL)
    {
        return 0;
    }

    /*
     * Read the first 10 bytes.
     */
    // Read the ID3 header from the file.
    if (fread(header, 1, 10, fp) != 10)
    {
        fclose(fp);
        return 0;
    }

    fclose(fp);

    /*
     * ID3v2 header starts with "ID3".
     */
    // Check for the ID3 file signature.
    if (header[0] == 'I' &&
        header[1] == 'D' &&
        header[2] == '3' &&
        header[3] == 4)
    {
        return 1;
    }
    return 0;
}