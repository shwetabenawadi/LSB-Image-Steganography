#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);

    	return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    int size_src_image = get_image_size_for_bmp(encInfo->fptr_src_image);

    //Move the secret_fptr to the last
    fseek(encInfo->fptr_secret, 0, SEEK_END);

    encInfo->size_secret_file = ftell(encInfo->fptr_secret);

    int data_size = (strlen(MAGIC_STRING)
                   + strlen(encInfo->extn_secret_file)
                   + encInfo->size_secret_file) * 8 + 64;

    if(data_size <= size_src_image)
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}


Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    //Check secret file extension
    char *extn = strrchr(argv[2], '.');

    if (extn != NULL && strlen(extn) < MAX_FILE_SUFFIX)
    {
        encInfo->secret_fname = argv[2];

        strcpy(encInfo->extn_secret_file, extn);
    }
    else
    {
        printf("ERROR: Secret file extension not found\n");
        return e_failure;
    }

    // Check source image extension
    if (strstr(argv[3], ".bmp") != NULL)
    {
        encInfo->src_image_fname = argv[3];
    }
    else
    {
        printf("ERROR: Source image must be .bmp\n");
        return e_failure;
    }

    // Check stego image extension
    if (argv[4] != NULL)
    {
        if (strstr(argv[4], ".bmp") != NULL)
        {
            encInfo->stego_image_fname = argv[4];
        }
        else
        {
            printf("ERROR: Stego image must be .bmp\n");
            return e_failure;
        }
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    rewind(fptr_src_image);
    char arr[54];
    fread(arr, 54, 1, fptr_src_image);
    fwrite(arr, 54, 1, fptr_dest_image);
    return e_success;
}

Status encode_magic_string(char *magic_string, EncodeInfo *encInfo)
{
    encode_string_to_image(magic_string, strlen(magic_string),encInfo);
    return e_success;
}

Status encode_size_extn(EncodeInfo *encInfo)
{
    char arr[32];
    fread(arr, 32, 1, encInfo->fptr_src_image);
    encode_int_to_image(strlen(encInfo->extn_secret_file), arr);
    fwrite(arr, 32, 1, encInfo->fptr_stego_image);
    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    encode_string_to_image(file_extn, strlen(file_extn), encInfo);
    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char arr[32];
    fread(arr, 32, 1, encInfo->fptr_src_image);
    encode_int_to_image(file_size, arr);
    fwrite(arr, 32, 1, encInfo->fptr_stego_image);
    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char str[encInfo->size_secret_file + 1];
    rewind(encInfo->fptr_secret);
    fread(str, encInfo->size_secret_file, 1, encInfo->fptr_secret);
    str[encInfo->size_secret_file] = '\0';
    encode_string_to_image(str, encInfo->size_secret_file, encInfo);
    return e_success;
}


Status do_encoding(EncodeInfo *encInfo)
{
    if(open_files(encInfo) == e_success)
    {
        printf("open files is completed\n");
    }
    else
    {
        printf("Open files failed\n");
        return e_failure;
    }

    if(check_capacity(encInfo) == e_success)
    {
        printf("Capacity check Successful!\n");
    }
    else
    {
        printf("ERROR: Insufficient capacity!\n");
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }

    copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image);

    encode_magic_string(MAGIC_STRING, encInfo);

    encode_size_extn(encInfo);

    encode_secret_file_extn(encInfo->extn_secret_file, encInfo);

    encode_secret_file_size(encInfo->size_secret_file, encInfo);

    encode_secret_file_data(encInfo);

    copy_remaining_img_data(encInfo->fptr_src_image,
                            encInfo->fptr_stego_image);

    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);

    return e_success;

}

void encode_string_to_image(const char *str, int size, EncodeInfo *encInfo)
{
    char arr[8];
    for(int i = 0; i < size ; i++)
    {
        fread(arr, 8, 1, encInfo->fptr_src_image);
        encode_byte_to_lsb(str[i], arr);
        fwrite(arr, 8, 1, encInfo->fptr_stego_image);
    }
}

void encode_byte_to_lsb(char ch, char *arr)
{
    unsigned char data = (unsigned char)ch;

    for (int i = 0; i < 8; i++)
    {
        arr[i] = (arr[i] & 0xFE) | ((data >> i) & 1);
    }

}

void encode_int_to_image(int size, char *arr)
{
    unsigned int num = (unsigned int)size;

    for (int i = 0; i < 32; i++)
    {
        arr[i] = (arr[i] & ~1) | ((num >> i) & 1U);
    }
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    while(fread(&ch, 1, 1, fptr_src) == 1)
    {
        fwrite(&ch, 1, 1, fptr_dest);
    }

    return e_success;
}