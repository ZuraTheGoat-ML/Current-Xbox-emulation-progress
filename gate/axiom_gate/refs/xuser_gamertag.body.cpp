    if (!user || !buffer || size == 0) return E_INVALIDARG;
    MockXUser* mock = (MockXUser*)user;
    if (!mock->signedIn) return E_GAMEUSER_NO_DEFAULT_USER;
    size_t len = strlen(mock->gamertag);
    if (len + 1 > size) {
        buffer[0] = 0;
        if (written) *written = len + 1;
        return HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER);
    }
    memcpy(buffer, mock->gamertag, len + 1);
    if (written) *written = len + 1;
    return S_OK;
}
