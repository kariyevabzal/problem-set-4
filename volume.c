
#include <stdio.h>
#include <stdint.h>

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        printf("Usage: ./volume input.wav output.wav\n");
        return 1;
    }

    FILE *input = fopen(argv[1], "rb");

    if (input == NULL)
    {
        printf("Could not open input file.\n");
        return 1;
    }

    FILE *output = fopen(argv[2], "wb");

    if (output == NULL)
    {
        printf("Could not open output file.\n");
        fclose(input);
        return 1;
    }

    unsigned char header[44];

    fread(header, sizeof(unsigned char), 44, input);
    fwrite(header, sizeof(unsigned char), 44, output);

    int16_t sample;

    float volume = 1.5;

    while (fread(&sample, sizeof(int16_t), 1, input) == 1)
    {
        float amplified = sample * volume;

        if (amplified > INT16_MAX)
        {
            amplified = INT16_MAX;
        }

        if (amplified < INT16_MIN)
        {
            amplified = INT16_MIN;
        }

        sample = (int16_t) amplified;

        fwrite(&sample, sizeof(int16_t), 1, output);
    }

    fclose(input);
    fclose(output);

    return 0;
}
