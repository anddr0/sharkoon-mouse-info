#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

const char MOUSE_INFO_PATH[] = "/tmp/sharkoon-mouse-info.txt";

int write_mouse_info(const char* text) {
    const int logs_file_fd = open(MOUSE_INFO_PATH, O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (logs_file_fd < 0) {
        perror("Ошибка открытия файла информации");
        return -1;
    }
    write(logs_file_fd, text, strlen(text));
    close(logs_file_fd);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Ошибка: Не задан путь к hidraw\n");
        return -1;
    }

    char* hidraw_path = argv[1];
    const int hidraw_file_fd = open(hidraw_path, O_RDONLY);

    if (hidraw_file_fd < 0) {
        perror("Ошибка открытия hidraw_file_fd");
        return -1;
    }

    setbuf(stdout, NULL);

    // Храним текущие значения
    int current_dpi = -1;
    int current_battery = -1;

    // Пишем стартовые значения в формате KEY=value, чтобы Питон не давился
    write_mouse_info("DPI_LEVEL=0\nBATTERY=0\n");
    printf("Слушаем устройство: %s\n", hidraw_path);

    while (1) {
        unsigned char reply[8] = {0};
        int bytes_read = read(hidraw_file_fd, reply, 8);
        
        if (bytes_read <= 0) {
            printf("Устройство отключено, выходим.\n");
            break;
        }

        if (bytes_read > 0 && reply[0] == 0xB5) {
            int needs_update = 0;

            // Ловим изменение DPI
            if (reply[1] == 0x20 && reply[5] != current_dpi) {
                current_dpi = reply[5];
                needs_update = 1;
                printf("Пойман пакет DPI: %02X\n", current_dpi);
            }
            // Ловим изменение БАТАРЕИ
            else if (reply[1] == 0x67 && reply[4] != current_battery) {
                current_battery = reply[4];
                needs_update = 1;
                printf("Пойман пакет Батареи: %d%%\n", current_battery);
            }

            // Если хоть что-то изменилось — перезаписываем файл целиком
            if (needs_update) {
                char message[64] = {0};
                sprintf(message, "DPI_LEVEL=%d\nBATTERY=%d\n",
                        current_dpi == -1 ? 0 : current_dpi,
                        current_battery == -1 ? 0 : current_battery);

                write_mouse_info(message);
                printf("Файл обновлен:\n%s", message);
            }
        }
    }

    close(hidraw_file_fd);
    return 0;
}