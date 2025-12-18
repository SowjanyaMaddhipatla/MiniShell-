CC = gcc
CFLAGS = -Wall -g -Iinclude

SRC = src/main.c src/a3_parsing.c src/tokenizer.c src/hop.c src/execute_cmd.c src/log.c src/commands.c src/partd.c src/parte.c
OBJ = main.o a3_parsing.o tokenizer.o hop.o execute_cmd.o log.o commands.o partd.o parte.o

TARGET = shell.out

# Default target
all: $(TARGET)

# Link object files to create the final executable
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ)

# Compilation rules
main.o: src/main.c include/a3_parsing.h
	$(CC) $(CFLAGS) -c src/main.c -o main.o

a3_parsing.o: src/a3_parsing.c include/a3_parsing.h
	$(CC) $(CFLAGS) -c src/a3_parsing.c -o a3_parsing.o

tokenizer.o: src/tokenizer.c include/a3_parsing.h
	$(CC) $(CFLAGS) -c src/tokenizer.c -o tokenizer.o

hop.o: src/hop.c include/hop.h
	$(CC) $(CFLAGS) -c src/hop.c -o hop.o

execute_cmd.o: src/execute_cmd.c include/execute_cmd.h
	$(CC) $(CFLAGS) -c src/execute_cmd.c -o execute_cmd.o

log.o: src/log.c include/log.h
	$(CC) $(CFLAGS) -c src/log.c -o log.o

commands.o: src/commands.c include/commands.h
	$(CC) $(CFLAGS) -c src/commands.c -o commands.o

partd.o: src/partd.c include/partd.h
	$(CC) $(CFLAGS) -c src/partd.c -o partd.o

parte.o: src/parte.c include/parte.h
	$(CC) $(CFLAGS) -c src/parte.c -o parte.o

# Clean up build artifacts
clean:
	rm -f *.o $(TARGET)


