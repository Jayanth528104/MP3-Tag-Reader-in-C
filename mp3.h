// Prevent multiple inclusion of this header file.
#ifndef MP3_H
#define MP3_H

// Include standard input and output declarations.
#include<stdio.h>
// Include memory management declarations.
#include<stdlib.h>
// Include string handling declarations.
#include<string.h>

// Define the frame ID buffer size.
#define FRAME_ID_SIZE 5
// Define the ID3 frame header size.
#define FRAME_HEADER_SIZE 10

/* Structure to store MP3 tag information */
// Define the structure used to store MP3 tag information.
typedef struct
{
    char title[256];
    char artist[256];
    char album[256];
    char year[32];
    char genre[256];
} MP3_TagInfo;

/* File functions */
// Declare the MP3 file opening function.
FILE *open_mp3_file(const char *filename);
// Declare the MP3 validation function.
int validate_mp3_file(const char *filename);

/* View functions */
// Declare the metadata viewing function.
void view_mp3(const char *filename);
// Declare the ID3 frame reading function.
int read_frame(FILE *fp, char *frame_id, unsigned char *data, int *data_size);

/* Edit functions */
// Declare the MP3 tag editing function.
int edit_mp3(const char *filename, const char *option, const char *new_value);

#endif