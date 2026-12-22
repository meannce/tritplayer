#include <stdio.h>
#include <stdint.h>
#include <string.h>

uint32_t read_u32_le (const unsigned char *p) {
  return p[0] + ((uint32_t)p[1] << 8) + ((uint32_t)p[2] << 16) + ((uint32_t)p[3] << 24);
}

uint16_t read_u16_le (const unsigned char *p) {
  return p[0] + ((uint16_t)p[1] << 8);
}

int main(int argc, char *argv[]) {
  // static 12-element array = 12 bytes
  unsigned char buffer[12];

  if (argc != 2) {
    fprintf(stderr, "usage: ./wavinfo directory\n");
    return 1;
  }

  FILE* fptr = fopen(argv[1], "rb");
  if (fptr == NULL) {
    perror("Error opening file");
    return 1;
  }

  // RIFF container must be 12 bytes
  size_t read = fread(buffer, 1, 12, fptr);
    if (read == 12) {
      uint32_t filesize = read_u32_le(buffer + 4);

      fprintf(stderr, "%.4s\n", buffer);     // "RIFF" - first 4 bytes of the array
      fprintf(stderr, "%.4s\n", buffer + 8); // "WAVE" - after 8 bytes, the 4 bytes of the array
      fprintf(stderr, "Filesize: %u\n", filesize);

      unsigned char chunk_header[8];

      while (fread(chunk_header, 1, 8, fptr) == 8) {
        uint32_t chunk_size = read_u32_le(chunk_header + 4);
        if (memcmp(chunk_header, "fmt ", 4) == 0) {
          fprintf(stderr, "%u\n", chunk_size);
          break;
        } else {
          fseek(fptr, chunk_size, SEEK_CUR); // skip chunk_size bytes from the current position the loop is into
        }
      }

      unsigned char fmt[16];
      read = fread(fmt, 1, 16, fptr);
      if (read == 16) {
        uint16_t channels = read_u16_le(fmt + 2);
        uint32_t sample_rate = read_u32_le(fmt + 4);
        uint16_t bit_depth = read_u16_le(fmt + 14);

        fprintf(stderr, "Channels: %u\n", channels);
        fprintf(stderr, "Sample Rate: %u\n", sample_rate);
        fprintf(stderr, "Bit Depth: %u\n", bit_depth);
      }

      unsigned char data[8];
      while (fread(data, 1, 8, fptr) == 8) {
        uint32_t chunk_size = read_u32_le(data + 4);
        if (memcmp(data, "data", 4) == 0) {
          fprintf(stderr, "%u\n", chunk_size);
          break;
        } else {
          fseek(fptr, chunk_size, SEEK_CUR);
        }
      }

      unsigned char pcm[4096];
      size_t n = fread(pcm, 1, sizeof(pcm), fptr);
      while (n > 0) {
        fwrite(pcm, 1, n, stdout);
        n = fread(pcm, 1, sizeof(pcm), fptr);
      }

      fclose(fptr);
      return 0;
  } else {
      fprintf(stderr, "%zu\n", read);
      fclose(fptr);
      return 1;
  }

}
