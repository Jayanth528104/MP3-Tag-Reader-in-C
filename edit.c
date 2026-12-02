// Include declarations required by the MP3 tag editor.
#include "mp3.h"

//Convert ID3v2.4 syncsafe frame size to integer.
// Convert the ID3v2.4 syncsafe frame size into an integer.
static int get_frame_size(const unsigned char *size_bytes)
{
    int size;

    size = ((size_bytes[0] & 0x7F) << 21) |
           ((size_bytes[1] & 0x7F) << 14) |
           ((size_bytes[2] & 0x7F) << 7) |
           (size_bytes[3] & 0x7F);

    return size;
}

// Get frame ID based on command-line option.
// Map the edit option to its corresponding ID3 frame.
static const char *get_frame_id(const char *option)
{
    if (strcmp(option, "-t") == 0)
    {
        return "TIT2";
    }
    if (strcmp(option, "-a") == 0)
    {
        return "TPE1";
    }
    if (strcmp(option, "-A") == 0)
    {
        return "TALB";
    }
    if (strcmp(option, "-y") == 0)
    {
        return "TDRL";
    }
    if (strcmp(option, "-g") == 0)
    {
        return "TCON";
    }
    return NULL;
}

static int is_target_frame(const unsigned char *frame_header,
                           const char *option,
                           const char *target_frame)
{
    if (strcmp(option, "-y") == 0)
    {
        if (memcmp(frame_header, "TDRL", 4) == 0 ||
            memcmp(frame_header, "TDRC", 4) == 0 ||
            memcmp(frame_header, "TYER", 4) == 0)
        {
            return 1;
        }

        return 0;
    }

    if (memcmp(frame_header, target_frame, 4) == 0)
    {
        return 1;
    }

    return 0;
}
//Edit MP3 tag.
// Edit the requested MP3 metadata tag.
int edit_mp3(const char *filename,
              const char *option,
              const char *new_value)
{
    FILE *fp;

    unsigned char header[10];
    unsigned char frame_header[FRAME_HEADER_SIZE];
    unsigned char *buffer;

    const char *target_frame;

    int tag_size;
    int bytes_read = 0;
    int frame_size;
    int new_size;

    /*
     * Validate new value.
     */
    if (new_value == NULL || strlen(new_value) == 0)
    {
        printf("ERROR: Tag value cannot be empty.\n");
        return EXIT_FAILURE;
    }

    //Get target frame.
    // Identify the frame to be updated.
    target_frame = get_frame_id(option);

    if (target_frame == NULL)
    {
        printf("ERROR: Invalid edit option '%s'.\n", option);
        printf("Available options: -t, -a, -A, -y, -g\n");
        return EXIT_FAILURE;
    }

    //Validate MP3 file.
    // Validate the input MP3 file before editing.
    if (!validate_mp3_file(filename))
    {
        FILE *test_fp = fopen(filename, "rb");

        if (test_fp == NULL)
        {
            printf("ERROR: Unable to open file '%s'.\n", filename);
        }
        else
        {
            printf("ERROR: '%s' is not a valid ID3v2.4 MP3 file.\n", filename);
            fclose(test_fp);
        }

        return EXIT_FAILURE;
    }

    //Open MP3 file for reading and writing.
    // Open the MP3 file in binary read/write mode.
    fp = fopen(filename, "rb+");

    if(fp == NULL)
    {
        printf("ERROR: Unable to open file '%s' for editing.\n",filename);
        return EXIT_FAILURE;
    }

    //Read ID3 header.
    if (fread(header, 1, 10, fp) != 10)
    {
        printf("ERROR: Unable to read ID3 header from '%s'.\n",filename);
        fclose(fp);
        return EXIT_FAILURE;
    }

    //Calculate ID3v2.4 tag size.
    // Calculate the total ID3v2.4 tag size.
    tag_size =
        ((header[6] & 0x7F) << 21) |
        ((header[7] & 0x7F) << 14) |
        ((header[8] & 0x7F) << 7) |
        (header[9] & 0x7F);

    /*
     * New frame data size.
     * First byte is the encoding byte.
     */
    // Calculate the size required for the new tag value.
    new_size = (int)strlen(new_value) + 1;

    //Allocate memory for new value.
    // Allocate memory for the new tag data.
    buffer = malloc((size_t)new_size);

    if (buffer == NULL)
    {
        printf("ERROR: Memory allocation failed while editing '%s'.\n",filename);
        fclose(fp);
        return EXIT_FAILURE;
    }

    //ISO-8859-1 encoding.
    buffer[0] = 0;
    memcpy(&buffer[1], new_value, strlen(new_value));

    //Search for required frame.
    // Search through the ID3 frames for the requested tag.
    while (bytes_read < tag_size)
    {
        /*
         * Read frame header.
         */
        if (fread(frame_header, 1, FRAME_HEADER_SIZE, fp) != FRAME_HEADER_SIZE)
        {
            break;
        }

        bytes_read += FRAME_HEADER_SIZE;

        /*
         * Empty frame indicates end of tags.
         */
        if (frame_header[0] == 0)
        {
            break;
        }

        /*
         * Get ID3v2.4 syncsafe frame size.
         */
        // Get the size of the current ID3 frame.
        frame_size = get_frame_size(&frame_header[4]);

        if (frame_size <= 0)
        {
            break;
        }

        /*
         * Make sure the frame does not
         * exceed the ID3 tag boundary.
         */
        if (bytes_read + frame_size > tag_size)
        {
            break;
        }

        /*
         * Check whether this is
         * the requested frame.
         */
        if (is_target_frame(frame_header,
                            option,
                            target_frame))
        {
            /*
             * The current implementation performs
             * in-place editing only.
             *
             * New value must fit inside
             * the existing frame.
             */
            if (new_size > frame_size)
            {
                printf("ERROR: New value is too large "
                       "for the existing tag.\n");

                printf("Existing frame size : %d bytes\n",
                       frame_size);

                printf("Required frame size : %d bytes\n",
                       new_size);

                free(buffer);
                fclose(fp);

                return EXIT_FAILURE;
            }

            /*
             * Write updated frame data.
             */
            if (fwrite(buffer,
                       1,
                       (size_t)new_size,
                       fp) != (size_t)new_size)
            {
                printf("ERROR: Failed to write "
                       "updated tag data.\n");

                free(buffer);
                fclose(fp);

                return EXIT_FAILURE;
            }

            /*
             * Fill remaining frame space with zero.
             */
            if (new_size < frame_size)
            {
                int remaining;
                unsigned char zero = 0;

                remaining = frame_size - new_size;

                while (remaining > 0)
                {
                    if (fwrite(&zero,
                               1,
                               1,
                               fp) != 1)
                    {
                        printf("ERROR: Failed to complete "
                               "tag update.\n");

                        free(buffer);
                        fclose(fp);

                        return EXIT_FAILURE;
                    }

                    remaining--;
                }
            }

            printf("\nSUCCESS: Tag updated successfully.\n");

            printf("Frame     : %.4s\n",
                   frame_header);

            printf("New value : %s\n",
                   new_value);

            free(buffer);
            fclose(fp);

            return EXIT_SUCCESS;
        }

        /*
         * Move to the next frame.
         */
        if (fseek(fp,
                  frame_size,
                  SEEK_CUR) != 0)
        {
            break;
        }

        bytes_read += frame_size;
    }

    /*
     * Required frame was not found.
     */
    printf("ERROR: Requested tag was not found "
           "in '%s'.\n",
           filename);

    free(buffer);
    fclose(fp);

    return EXIT_FAILURE;
}