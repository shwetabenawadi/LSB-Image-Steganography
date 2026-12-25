
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "decode.h"
#include "common.h"

/* Function to open the stego image */

Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");

    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        return e_failure;
    }

    return e_success;
}

/* Validate decoding arguments */

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    char *ext = strrchr(argv[2], '.');

    if (ext == NULL || strcmp(ext, ".bmp") != 0)
    {
        printf("ERROR: Stego image must be .bmp\n");
        return e_failure;
    }

    decInfo->stego_image_fname = argv[2];

    if (argv[3] != NULL)
        decInfo->output_fname = argv[3];
    else
        decInfo->output_fname = "decode_output";

    return e_success;
}

/* Decode one byte from 8 image bytes */

void decode_byte_from_lsb(char *data, char *image_buffer)
{
    unsigned char ch = 0;

    for (int i = 0; i < 8; i++)
    {
        ch |= ((unsigned char)image_buffer[i] & 1) << i;
    }

    *data = ch;
}

/* Decode multiple bytes from image */

Status decode_data_from_image(char *data, int size, FILE *fptr_stego_image)
{
    char image_buffer[8];

    for (int i = 0; i < size; i++)
    {
        if (fread(image_buffer, 8, 1, fptr_stego_image) != 1)
            return e_failure;

        decode_byte_from_lsb(&data[i], image_buffer);
    }

    return e_success;
}

/* Decode 32-bit integer from image */

static Status decode_int_from_image(int *value, FILE *fptr_stego_image)
{
    unsigned int num = 0;
    char image_buffer[32];

    if (fread(image_buffer, 32, 1, fptr_stego_image) != 1)
            return e_failure;

    for (int i = 0; i < 32; i++)
    {
        num |= ((unsigned int)(unsigned char)image_buffer[i] & 1U) << i;
    }

    *value = (int)num;

    return e_success;
}

/* Decode and verify magic string */

Status decode_magic_string(DecodeInfo *decInfo)
{
    char magic_string[strlen(MAGIC_STRING) + 1];

    if (decode_data_from_image(magic_string,
                               strlen(MAGIC_STRING),
                               decInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }

    magic_string[strlen(MAGIC_STRING)] = '\0';

    if (strcmp(magic_string, MAGIC_STRING) == 0)
    {
        printf("INFO: Magic string verified successfully!\n");
        return e_success;
    }

    printf("ERROR: Magic string verification failed!\n");
    return e_failure;
}

/* Decode secret file extension size */

Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    if (decode_int_from_image(&decInfo->size_extn,
                              decInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }

    if (decInfo->size_extn <= 0 ||
        decInfo->size_extn >= MAX_FILE_SUFFIX)
    {
        printf("ERROR: Invalid extension size!\n");
        return e_failure;
    }

    return e_success;
}

/* Decode secret file extension */

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    if (decode_data_from_image(decInfo->extn_secret_file,
                               decInfo->size_extn,
                               decInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }

    decInfo->extn_secret_file[decInfo->size_extn] = '\0';

    printf("INFO: Secret file extension: %s\n",
           decInfo->extn_secret_file);

    return e_success;
}

/* Decode secret file size */

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    int size;

    if (decode_int_from_image(&size,
                              decInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }

    if (size < 0)
        return e_failure;

    decInfo->size_secret_file = size;

    printf("INFO: Secret file size: %ld bytes\n",
           decInfo->size_secret_file);

    return e_success;
}

/* Decode secret file data */

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char data;

    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
        if (decode_data_from_image(&data, 1,
                                   decInfo->fptr_stego_image) == e_failure)
        {
            return e_failure;
        }

        if (fwrite(&data, 1, 1, decInfo->fptr_output) != 1)
            return e_failure;
    }

    return e_success;
}

/* Main decoding process */

Status do_decoding(DecodeInfo *decInfo)
{
    char output_file[256];

    if (open_decode_files(decInfo) == e_failure)
    {
        printf("ERROR: Unable to open stego image!\n");
        return e_failure;
    }

    /* Skip 54-byte BMP header */

    fseek(decInfo->fptr_stego_image, 54, SEEK_SET);

    /* Decode magic string */

    if (decode_magic_string(decInfo) == e_failure)
        goto failure;

    /* Decode extension size */

    if (decode_secret_file_extn_size(decInfo) == e_failure)
        goto failure;

    /* Decode extension */

    if (decode_secret_file_extn(decInfo) == e_failure)
        goto failure;

    /* Decode secret file size */

    if (decode_secret_file_size(decInfo) == e_failure)
        goto failure;

    /* Create output filename with extracted extension */

    if (snprintf(output_file, sizeof(output_file), "%s%s",
                 decInfo->output_fname,
                 decInfo->extn_secret_file) >= sizeof(output_file))
    {
        printf("ERROR: Output filename is too long!\n");
        goto failure;
    }

    decInfo->fptr_output = fopen(output_file, "wb");

    if (decInfo->fptr_output == NULL)
    {
        perror("fopen");
        goto failure;
    }

    /* Decode secret file contents */

    if (decode_secret_file_data(decInfo) == e_failure)
        goto failure;

    fclose(decInfo->fptr_output);
    fclose(decInfo->fptr_stego_image);

    printf("INFO: Output file created: %s\n", output_file);

    return e_success;

failure:

    if (decInfo->fptr_output != NULL)
        fclose(decInfo->fptr_output);

    fclose(decInfo->fptr_stego_image);

    return e_failure;
}
