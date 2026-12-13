#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
typedef uint8_t BYTE;
int main(void)
{
    char input[100];
    printf("Enter input file name: ");
    scanf("%99s", input);
    FILE *file = fopen(input, "rb");
    if (file == NULL)
    {
        printf("Could not open file.\n");
        return 1;
    }
    BYTE buffer[512];
    int count = 0;
    FILE *img = NULL;
    char filename[8];
    while (fread(buffer, 1, 512, file) == 512)
    {
        if (buffer[0] == 0xff &&
            buffer[1] == 0xd8 &&
            buffer[2] == 0xff &&
            (buffer[3] & 0xf0) == 0xe0)
        {
            if (img != NULL)
            {
                fclose(img);
            }
            sprintf(filename, "%03i.jpg", count);
            img = fopen(filename, "wb");
            if (img == NULL)
            {
                printf("Could not create image file.\n");
                fclose(file);
                return 1;
            }
            count++;
        }
        if (img != NULL)
        {
            fwrite(buffer, 1, 512, img);
        }
    }
    if (img != NULL)
    {
        fclose(img);
    }
    fclose(file);
    printf("Recovered %i images.\n", count);
    return 0;
}
