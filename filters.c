
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

#pragma pack(push, 1)

typedef struct
{
    uint16_t bfType;
    uint32_t bfSize;
    uint16_t bfReserved1;
    uint16_t bfReserved2;
    uint32_t bfOffBits;
} BITMAPFILEHEADER;

typedef struct
{
    uint32_t biSize;
    int32_t biWidth;
    int32_t biHeight;
    uint16_t biPlanes;
    uint16_t biBitCount;
    uint32_t biCompression;
    uint32_t biSizeImage;
    int32_t biXPelsPerMeter;
    int32_t biYPelsPerMeter;
    uint32_t biClrUsed;
    uint32_t biClrImportant;
} BITMAPINFOHEADER;

#pragma pack(pop)

typedef struct
{
    unsigned char rgbtBlue;
    unsigned char rgbtGreen;
    unsigned char rgbtRed;
} RGBTRIPLE;

void grayscale(int height, int width, RGBTRIPLE image[height][width]);
void sepia(int height, int width, RGBTRIPLE image[height][width]);
void reflect(int height, int width, RGBTRIPLE image[height][width]);
void blur(int height, int width, RGBTRIPLE image[height][width]);

int main(void)
{
    char input[256];
    char output[256];
    int choice;

    printf("Input BMP file: ");
    scanf("%255s", input);

    printf("Output BMP file: ");
    scanf("%255s", output);

    printf("\n1 - Grayscale\n");
    printf("2 - Sepia\n");
    printf("3 - Reflect\n");
    printf("4 - Blur\n");
    printf("Choose filter: ");
    scanf("%d", &choice);

    FILE *in = fopen(input, "rb");

    if (in == NULL)
    {
        printf("Could not open input file.\n");
        return 1;
    }

    BITMAPFILEHEADER bf;
    BITMAPINFOHEADER bi;

    fread(&bf, sizeof(bf), 1, in);
    fread(&bi, sizeof(bi), 1, in);

    if (bf.bfType != 0x4D42 || bi.biBitCount != 24 ||
        bi.biCompression != 0 || bi.biHeight <= 0 ||
        bi.biSize != 40 || bi.biPlanes != 1)
    {
        printf("Unsupported BMP format.\n");
        fclose(in);
        return 1;
    }

    int width = bi.biWidth;
    int height = bi.biHeight;

    if (width <= 0 || width > 10000 || height > 10000)
    {
        printf("Invalid image dimensions.\n");
        fclose(in);
        return 1;
    }

    RGBTRIPLE (*image)[width] = malloc(height * sizeof(*image));

    if (image == NULL)
    {
        printf("Memory allocation failed.\n");
        fclose(in);
        return 1;
    }

    int padding = (4 - (width * sizeof(RGBTRIPLE)) % 4) % 4;

    fseek(in, bf.bfOffBits, SEEK_SET);

    for (int i = 0; i < height; i++)
    {
        fread(image[i], sizeof(RGBTRIPLE), width, in);
        fseek(in, padding, SEEK_CUR);
    }

    fclose(in);

    switch (choice)
    {
        case 1:
            grayscale(height, width, image);
            break;
        case 2:
            sepia(height, width, image);
            break;
        case 3:
            reflect(height, width, image);
            break;
        case 4:
            blur(height, width, image);
            break;
        default:
            printf("Invalid filter.\n");
            free(image);
            return 1;
    }

    FILE *out = fopen(output, "wb");

    if (out == NULL)
    {
        printf("Could not create output file.\n");
        free(image);
        return 1;
    }

    bf.bfSize = bf.bfOffBits + height * (width * sizeof(RGBTRIPLE) + padding);
    bi.biSizeImage = height * (width * sizeof(RGBTRIPLE) + padding);

    fwrite(&bf, sizeof(bf), 1, out);
    fwrite(&bi, sizeof(bi), 1, out);

    unsigned char zero[3] = {0, 0, 0};

    for (int i = 0; i < height; i++)
    {
        fwrite(image[i], sizeof(RGBTRIPLE), width, out);
        fwrite(zero, padding, 1, out);
    }

    fclose(out);
    free(image);

    printf("Image saved successfully!\n");

    return 0;
}

void grayscale(int height, int width, RGBTRIPLE image[height][width])
{
    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int avg = round((image[i][j].rgbtRed +
                             image[i][j].rgbtGreen +
                             image[i][j].rgbtBlue) / 3.0);

            image[i][j].rgbtRed = avg;
            image[i][j].rgbtGreen = avg;
            image[i][j].rgbtBlue = avg;
        }
    }
}

void sepia(int height, int width, RGBTRIPLE image[height][width])
{
    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int red = image[i][j].rgbtRed;
            int green = image[i][j].rgbtGreen;
            int blue = image[i][j].rgbtBlue;

            int sepiaRed = round(.393 * red + .769 * green + .189 * blue);
            int sepiaGreen = round(.349 * red + .686 * green + .168 * blue);
            int sepiaBlue = round(.272 * red + .534 * green + .131 * blue);

            image[i][j].rgbtRed = sepiaRed > 255 ? 255 : sepiaRed;
            image[i][j].rgbtGreen = sepiaGreen > 255 ? 255 : sepiaGreen;
            image[i][j].rgbtBlue = sepiaBlue > 255 ? 255 : sepiaBlue;
        }
    }
}

void reflect(int height, int width, RGBTRIPLE image[height][width])
{
    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width / 2; j++)
        {
            RGBTRIPLE temp = image[i][j];
            image[i][j] = image[i][width - 1 - j];
            image[i][width - 1 - j] = temp;
        }
    }
}

void blur(int height, int width, RGBTRIPLE image[height][width])
{
    RGBTRIPLE (*copy)[width] = malloc(height * sizeof(*copy));

    if (copy == NULL)
    {
        return;
    }

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            copy[i][j] = image[i][j];
        }
    }

    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            int red = 0, green = 0, blue = 0;
            int count = 0;

            for (int di = -1; di <= 1; di++)
            {
                for (int dj = -1; dj <= 1; dj++)
                {
                    int ni = i + di;
                    int nj = j + dj;

                    if (ni >= 0 && ni < height && nj >= 0 && nj < width)
                    {
                        red += copy[ni][nj].rgbtRed;
                        green += copy[ni][nj].rgbtGreen;
                        blue += copy[ni][nj].rgbtBlue;
                        count++;
                    }
                }
            }

            image[i][j].rgbtRed = round((float) red / count);
            image[i][j].rgbtGreen = round((float) green / count);
            image[i][j].rgbtBlue = round((float) blue / count);
        }
    }

    free(copy);
}
