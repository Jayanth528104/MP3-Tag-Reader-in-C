#include "mp3.h"

/*
 * Convert ID3v2.4 syncsafe frame size
 * into an integer.
 */
static int get_frame_size(const unsigned char *size_bytes)
{
    return ((size_bytes[0] & 0x7F) << 21) |
           ((size_bytes[1] & 0x7F) << 14) |
           ((size_bytes[2] & 0x7F) << 7) |
           (size_bytes[3] & 0x7F);
}

/*
 * Remove unwanted characters
 * from tag data.
 */
static void clean_string(char *str, int size)
{
    int i;

    for (i = 0; i < size; i++)
    {
        if (str[i] == '\0' ||
            str[i] == '\n' ||
            str[i] == '\r')
        {
            str[i] = '\0';
            break;
        }
    }
}

/*
 * Read one ID3 frame.
 *
 * Large frames are skipped safely so that
 * the file pointer remains correctly aligned.
 */
int read_frame(FILE *fp,
               char *frame_id,
               unsigned char *data,
               int *data_size)
{
    unsigned char header[FRAME_HEADER_SIZE];
    int size;

    if (fread(header,
              1,
              FRAME_HEADER_SIZE,
              fp) != FRAME_HEADER_SIZE)
    {
        return 0;
    }

    /*
     * Empty frame.
     */
    if (header[0] == 0)
    {
        return 0;
    }

    /*
     * Copy frame ID.
     */
    frame_id[0] = header[0]; 
    frame_id[1] = header[1];
    frame_id[2] = header[2];
    frame_id[3] = header[3];
    frame_id[4] = '\0';

    /*
     * ID3v2.4 syncsafe frame size.
     */
    size = get_frame_size(&header[4]);

    if (size <= 0)
    {
        return 0;
    }

    /*
     * Skip frames larger than
     * the supplied data buffer.
     */
    if (size > 255)
    {
        if (fseek(fp, size, SEEK_CUR) != 0)
        {
            return 0;
        }

        *data_size = 0;

        return 1;
    }

    /*
     * Read frame data.
     */
    if (fread(data,
              1,
              (size_t)size,
              fp) != (size_t)size)
    {
        return 0;
    }

    *data_size = size;

    return 1;
}

/*
 * Display MP3 metadata.
 */
static void display_tags(FILE *fp)
{
    unsigned char header[10];
    unsigned char frame_header[FRAME_HEADER_SIZE];
    unsigned char data[256];

    char frame_id[FRAME_ID_SIZE];

    int frame_size;
    int tag_size;
    int bytes_read = 0;

    /*
     * Read ID3 header.
     */
    if (fread(header, 1, 10, fp) != 10)
    {
        printf("ERROR: Unable to read ID3 header.\n");

        return;
    }

    /*
     * Validate ID3v2.4 header.
     */
    if (header[0] != 'I' ||
        header[1] != 'D' ||
        header[2] != '3' ||
        header[3] != 4)
    {
        printf("ERROR: Unsupported or invalid "
               "ID3v2.4 header.\n");

        return;
    }

    /*
     * Calculate ID3v2.4 tag size.
     */
    tag_size =
        ((header[6] & 0x7F) << 21) |
        ((header[7] & 0x7F) << 14) |
        ((header[8] & 0x7F) << 7) |
        (header[9] & 0x7F);

    printf("\n");
    printf("------------------------------------------------\n");
    printf("              MP3 TAG INFORMATION\n");
    printf("------------------------------------------------\n");

    /*
     * Read frames.
     */
    while (bytes_read < tag_size)
    {
        /*
         * Make sure enough bytes remain
         * for a complete frame header.
         */
        if (tag_size - bytes_read < FRAME_HEADER_SIZE)
        {
            break;
        }

        /*
         * Read frame header.
         */
        if (fread(frame_header,
                  1,
                  FRAME_HEADER_SIZE,
                  fp) != FRAME_HEADER_SIZE)
        {
            break;
        }

        bytes_read += FRAME_HEADER_SIZE;

        /*
         * Empty frame indicates end.
         */
        if (frame_header[0] == 0)
        {
            break;
        }

        /*
         * Extract frame ID.
         */
        frame_id[0] = frame_header[0];
        frame_id[1] = frame_header[1];
        frame_id[2] = frame_header[2];
        frame_id[3] = frame_header[3];
        frame_id[4] = '\0';

        /*
         * Get ID3v2.4 syncsafe frame size.
         */
        frame_size = get_frame_size(&frame_header[4]);

        if (frame_size <= 0)
        {
            break;
        }

        /*
         * Do not read outside
         * the declared ID3 tag.
         */
        if (bytes_read + frame_size > tag_size)
        {
            break;
        }

        /*
         * Skip large frames such as APIC.
         */
        if (frame_size > 255)
        {
            if (fseek(fp,
                      frame_size,
                      SEEK_CUR) != 0)
            {
                break;
            }

            bytes_read += frame_size;

            continue;
        }

        /*
         * Read frame data.
         */
        if (fread(data,
                  1,
                  (size_t)frame_size,
                  fp) != (size_t)frame_size)
        {
            break;
        }

        bytes_read += frame_size;

        /*
         * Ensure null termination.
         *
         * data has 256 bytes and frame_size
         * is at most 255.
         */
        data[frame_size] = '\0';

        /*
         * Text frames contain one
         * encoding byte.
         */
        if (frame_size > 1)
        {
            clean_string((char *)&data[1],
                         frame_size - 1);
        }
        else
        {
            data[1] = '\0';
        }

        /*
         * Display supported metadata.
         */
        if (strcmp(frame_id, "TIT2") == 0)
        {
            printf("Title  : %s\n",
                   &data[1]);
        }

        else if (strcmp(frame_id, "TPE1") == 0)
        {
            printf("Artist : %s\n",
                   &data[1]);
        }

        else if (strcmp(frame_id, "TALB") == 0)
        {
            printf("Album  : %s\n",
                   &data[1]);
        }

        else if (strcmp(frame_id, "TYER") == 0 ||
                 strcmp(frame_id, "TDRC") == 0 ||
                 strcmp(frame_id, "TDRL") == 0)
        {
            printf("Year   : %s\n",
                   &data[1]);
        }

        else if (strcmp(frame_id, "TCON") == 0)
        {
            printf("Genre  : %s\n",
                   &data[1]);
        }
    }

    printf("------------------------------------------------\n");
}

/*
 * View complete MP3 metadata.
 */
void view_mp3(const char *filename)
{
    FILE *fp;

    /*
     * Validate file.
     */
    if (!validate_mp3_file(filename))
    {
        FILE *test_fp = fopen(filename, "rb");

        if (test_fp == NULL)
        {
            printf("ERROR: Unable to open file '%s'.\n",
                   filename);
        }
        else
        {
            printf("ERROR: '%s' is not a valid "
                   "ID3v2.4 MP3 file.\n",
                   filename);

            fclose(test_fp);
        }

        return;
    }

    /*
     * Open file.
     */
    fp = open_mp3_file(filename);

    if (fp == NULL)
    {
        return;
    }

    /*
     * Display metadata.
     */
    display_tags(fp);

    fclose(fp);
}