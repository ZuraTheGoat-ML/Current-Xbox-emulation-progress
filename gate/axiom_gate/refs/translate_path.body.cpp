    if (!map || !xboxPath || !outPcPath || outSize == 0) return FALSE;
    size_t prefixLen = strlen(map->xboxPrefix);
    if (prefixLen == 0) return FALSE;
    if (_strnicmp(xboxPath, map->xboxPrefix, prefixLen) != 0) return FALSE;
    int n = snprintf(outPcPath, outSize, "%s%s", map->pcRootDir, xboxPath + prefixLen);
    if (n < 0 || (size_t)n >= outSize) { outPcPath[0] = 0; return FALSE; }
    for (char* p = outPcPath; *p; ++p) if (*p == '/') *p = '\\';
    return TRUE;
}
