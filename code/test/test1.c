#include <stdio.h>
#include <stdlib.h>

#pragma pack(push, 1) // 确保结构体按1字节对齐
typedef struct {
    unsigned short bfType;      // 文件类型，必须是"BM"
    unsigned int bfSize;        // 文件大小
    unsigned short bfReserved1; // 保留字段
    unsigned short bfReserved2; // 保留字段
    unsigned int bfOffBits;     // 像素数据的偏移量
} BITMAPFILEHEADER;

typedef struct {
    unsigned int biSize;         // 信息头大小
    int biWidth;                 // 图像宽度
    int biHeight;                // 图像高度
    unsigned short biPlanes;     // 颜色平面数（必须为1）
    unsigned short biBitCount;   // 每像素位数
    unsigned int biCompression;  // 压缩类型
    unsigned int biSizeImage;    // 图像数据大小
    int biXPelsPerMeter;         // 水平分辨率
    int biYPelsPerMeter;         // 垂直分辨率
    unsigned int biClrUsed;      // 使用的颜色数
    unsigned int biClrImportant; // 重要颜色数
} BITMAPINFOHEADER;
#pragma pack(pop) // 恢复默认对齐方式

int main() {
    const char *filename = "input.bmp";
    FILE *file = fopen(filename, "rb");
    if (!file) {
        printf("Error opening file\n");
        return 1;
    }

    // 读取文件头
    BITMAPFILEHEADER fileHeader;
    fread(&fileHeader, sizeof(BITMAPFILEHEADER), 1, file);
    if (fileHeader.bfType != 0x4D42) { // 检查是否是BMP文件
        printf("Not a BMP file\n");
        fclose(file);
        return 1;
    }

    // 读取信息头
    BITMAPINFOHEADER infoHeader;
    fread(&infoHeader, sizeof(BITMAPINFOHEADER), 1, file);

    // 输出图像信息
    printf("Image width: %d\n", infoHeader.biWidth);
    printf("Image height: %d\n", infoHeader.biHeight);
    printf("Bit count: %d\n", infoHeader.biBitCount);

    // 计算每行像素数据的字节数（考虑4字节对齐）
    //int rowSize = ((infoHeader.biWidth * infoHeader.biBitCount + 31) / 32) * 4;
    int rowSize = (((infoHeader.biWidth * infoHeader.biBitCount) >> 3) + 3)& (~3);
    int imageSize = rowSize * infoHeader.biHeight;

    printf("rowSize : %d\n", rowSize);

    // 分配内存并读取像素数据
    unsigned char *pixelData = (unsigned char *)malloc(imageSize);
    fseek(file, fileHeader.bfOffBits, SEEK_SET); // 跳转到像素数据
    fread(pixelData, 1, imageSize, file);

    // 示例：将图像转换为灰度图
    if (infoHeader.biBitCount == 24) { // 仅处理24位BMP
        for (int y = 0; y < infoHeader.biHeight; y++) {
            for (int x = 0; x < infoHeader.biWidth; x++) {
                unsigned char *pixel = pixelData + y * rowSize + x * 3;
                unsigned char b = pixel[0];
                unsigned char g = pixel[1];
                unsigned char r = pixel[2];
                unsigned char gray = (unsigned char)(0.299 * r + 0.587 * g + 0.114 * b);
                pixel[0] = pixel[1] = pixel[2] = gray; // 替换为灰度值
            }
        }
    }

    // 保存处理后的图像
    const char *outputFilename = "output.bmp";
    FILE *outputFile = fopen(outputFilename, "wb");
    if (!outputFile) {
        printf("Error creating output file\n");
        free(pixelData);
        fclose(file);
        return 1;
    }

    // 写入文件头和信息头
    fwrite(&fileHeader, sizeof(BITMAPFILEHEADER), 1, outputFile);
    fwrite(&infoHeader, sizeof(BITMAPINFOHEADER), 1, outputFile);

    // 写入像素数据
    fseek(outputFile, fileHeader.bfOffBits, SEEK_SET);
    fwrite(pixelData, 1, imageSize, outputFile);

    // 释放资源
    free(pixelData);
    fclose(file);
    fclose(outputFile);

    printf("Image processed and saved as %s\n", outputFilename);
    return 0;
}