extern const char primevalExecutableMessage[];

/* Opened for both reading and writing by the linked-game setup. */
char serialDevicePath[] __attribute__((section(".sdata"), aligned(4))) = "sio:";

/* The retail pointer targets the hidden message. Its runtime use is unknown. */
const char *primevalMessagePointer __attribute__((section(".sdata"))) = primevalExecutableMessage;
