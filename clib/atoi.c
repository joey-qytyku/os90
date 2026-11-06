int  atoi(const char* s)  { return (int)strtol(s, NULL, 10); }
long atol(const char* s)  { return atoi(s); }
long atoll(const char* s) { return strtoll(s, NULL, 10); }
