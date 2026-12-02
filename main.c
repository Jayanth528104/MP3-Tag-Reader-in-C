/*
    Name         : M K JAYANTH KUMAR
    
    Project Title: MP3 Tag Reader

    Description:
    The MP3 Tag Reader and Editor is a command-line application developed using the C programming language for managing metadata stored in MP3 audio files.
    The application enables users to read and display essential tag information, including Title, Artist, Album, Year, and Genre. It also allows users to 
    modify selected metadata fields through command-line options and update the information directly in the MP3 file.
    The project reads the ID3v2.4 tag structure, processes metadata frames, and performs binary file operations to locate and update the required 
    tag information. The editing process is designed to modify metadata without changing the actual audio content of the MP3 file.
    The application also includes error handling and validation for invalid files, incorrect command-line arguments, unsupported options, 
    empty tag values, and metadata values that exceed the available frame size.
    This project demonstrates the practical use of C programming concepts such as binary file handling, command-line arguments, pointers, 
    dynamic memory allocation, string manipulation, functions, validation, error handling, and structured data processing.
*/

// Include declarations required by the MP3 Tag Reader.
#include "mp3.h"

// Display valid command-line usage instructions.
void print_usage(void)
{
    printf("\nMP3 Tag Reader\n");
    printf("----------------------------\n");
    printf("View:\n");
    printf("./mp3tag -v song.mp3\n\n");

    printf("Edit:\n");
    printf("./mp3tag -e -t \"New Title\" song.mp3\n");
    printf("./mp3tag -e -a \"New Artist\" song.mp3\n");
    printf("./mp3tag -e -A \"New Album\" song.mp3\n");
    printf("./mp3tag -e -y \"2025\" song.mp3\n");
    printf("./mp3tag -e -g \"Rock\" song.mp3\n\n");
}

// Process command-line arguments and execute the requested operation.
int main(int argc, char *argv[])
{
    // Check whether a command-line option was provided.
    if (argc < 2)
    {
        printf("ERROR: No arguments provided.\n");
        print_usage();
        return EXIT_FAILURE;
    }

    /*
     * View operation
     * ./mp3tag -v song.mp3
     */
    // Handle the MP3 metadata viewing operation.
    if (strcmp(argv[1], "-v") == 0)
    {
        if (argc != 3)
        {
            printf("ERROR: Invalid arguments for view operation.\n");
            printf("Usage: ./mp3tag -v <filename>\n");
            return EXIT_FAILURE;
        }

        // Display metadata from the specified MP3 file.
        view_mp3(argv[2]);
    }

    /*
     * Edit operation
     * ./mp3tag -e -t "New Title" song.mp3
     */
    // Handle the MP3 metadata editing operation.
    else if (strcmp(argv[1], "-e") == 0)
    {
        if (argc != 5)
        {
            printf("ERROR: Invalid arguments for edit operation.\n");
            printf("Usage: ./mp3tag -e <-t|-a|-A|-y|-g> \"value\" <filename>\n");
            return EXIT_FAILURE;
        }

        // Update the selected MP3 metadata tag.
        if (edit_mp3(argv[4], argv[2], argv[3]) != EXIT_SUCCESS)
        {
            return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
    }

    // Handle an invalid command-line option.
    else
    {
        printf("ERROR: Invalid option '%s'.\n", argv[1]);
        printf("Use -v for viewing tags or -e for editing tags.\n");
        print_usage();
        return EXIT_FAILURE;
    }
}