#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "decode.h"

OperationType check_operation_type(char *argv[])
{
    if(strcmp(argv[1], "-e")==0)
        return e_encode;
    else if(strcmp(argv[1], "-d")==0)
        return e_decode;
    else
        return e_unsupported;

}

int main(int argc , char *argv[])
{
    if (argc < 2)
    {
        printf("Error: Insufficient arguments!\n");
        return e_failure;
    }

    OperationType res = check_operation_type(argv);

    if(res == e_encode)
    {

        // do_encode
        EncodeInfo encInfo;
        if(read_and_validate_encode_args(argv, &encInfo) == e_success)
        {
            // ptintf("Encoding is selected and validated\n");
            if(do_encoding(&encInfo) == e_success)
            {
                printf("INFO: Encoding is completed successfully!\n");
                return e_success;
            }
            else
            {
                printf("Error: Encoding is failed!\n");
                return e_failure;
            }
        }
        else
        {
            printf("Error: Encoding validation failed!\n");
            return e_failure;
        }
    }
    else if(res == e_decode)
    {
        //do_decode
        if (argc < 3)
        {
            printf("Error: Missing stego image filename\n");
            printf("Usage: ./a.out -d <encoded.bmp_file> [output_filename]\n");
            return e_failure;
        }

        DecodeInfo decInfo;

        decInfo.stego_image_fname = argv[2];

        if (argc >= 4)
            decInfo.output_fname = argv[3];
        else
            decInfo.output_fname = "decode_output";

        if (do_decoding(&decInfo) == e_success)
        {
            printf("INFO: Decoding is completed successfully!\n");
            return e_success;
        }
        else
        {
            printf("Error: Decoding failed!\n");
            return e_failure;
        }
    }
    else
    {
        printf("Error: Unsupported operation!\n");
        return e_failure;

    }
    return e_success;
}
