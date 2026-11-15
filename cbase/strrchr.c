/* Copyright 2026 Joey Qytyku */



char* strrchr(const char* str, int c)
{
	const char* last = 0;

	do {
		if (*str == c)
			last = str;
	} while (*str++ != 0);

	return (char*)last;
}
