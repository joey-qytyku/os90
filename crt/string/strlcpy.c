unsigned long strlcpy(char* dst, const char* src, unsigned long size)
{
    size_t ret = 0;

	if (size == 0)
		return 0;

    while (ret < size - 1 && (*dst++ = *src++))
        ret++;

    *dst = 0;

    return ret;
}
