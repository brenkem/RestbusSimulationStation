typedef int8_t (*FunctionCallback)(uint8_t order, uint16_t start, uint16_t length, uint8_t mtu, struct canfd_frame *cf);
FunctionCallback functions[] = { &func0, &func1, &func2 };
