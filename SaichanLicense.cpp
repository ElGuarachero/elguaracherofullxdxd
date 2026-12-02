#include "SaichanLicense.h"

#if defined(_WIN32)
 #define NOMINMAX
 #include <windows.h>
 #include <wincrypt.h>
 #include <bcrypt.h>
 #include <winhttp.h>
 #include <winreg.h>
 #include <vector>
 #include <atomic>
 #include <cstring>
 #include <cstdio>
 #include <string>
 #include <algorithm>
 #pragma comment(lib, "bcrypt.lib")
 #pragma comment(lib, "crypt32.lib")
 #pragma comment(lib, "winhttp.lib")
 #pragma comment(lib, "advapi32.lib")
#endif

namespace SaichanLicense
{
    namespace
    {
        std::atomic<bool> licensed { false };
        const juce::String apiHost = "saichan-license-api.federodriguez.workers.dev";
        const juce::String apiPath = "/v1/activate";
        const juce::String productId = "EL-MAESTRO-SAICHAN";
        const char* publicModulusHex =
            "A4E8914580FAE81FEA2FA81FA8C39B59AABD51E81CD0E22FAB98651B0B3517BCF24EEFA04EAB5515DD3A8D2E0C66317999039D9AAA02A7C9C0262C7DFD7E4701F5D1F8C420295D89A1C4DCAEAABEEA2002C67621254E8445FA135E066184D755A3492D991BBAA94F8129662B533E0917C37B80D928973CFBDFC7CF00A6E4157D3D66E2156A5765EDB0A1C79512B676D17FF739EE1C62E3DB7F75BEABC0168EA4F32FB636DE72DC74E96C72338ADD3ACA7E7B1EDFFC5826BA219BA181955334A6051D0B4FD931BA6F5CC9C0D71AF600CA06A84E117E9FF5D4C44071357D22291BBBCC6779A8370979B3E0BCD2EB4E0EBC68572DDA4205437A173371E38D213E5F";

#if defined(_WIN32)
        juce::File licenseFile()
        {
            auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                           .getChildFile ("FEDE RODRIGUEZ").getChildFile ("EL MAESTRO SAICHAN");
            dir.createDirectory();
            return dir.getChildFile ("license.dat");
        }

        bool getMachineGuid (juce::String& result)
        {
            HKEY key = nullptr;
            if (RegOpenKeyExW (HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Cryptography", 0,
                               KEY_READ | KEY_WOW64_64KEY, &key) != ERROR_SUCCESS)
                return false;
            wchar_t value[256] = {};
            DWORD bytes = sizeof (value), type = 0;
            const auto status = RegQueryValueExW (key, L"MachineGuid", nullptr, &type,
                                                   reinterpret_cast<BYTE*> (value), &bytes);
            RegCloseKey (key);
            if (status != ERROR_SUCCESS || type != REG_SZ) return false;
            result = juce::String (value).trim();
            return result.length() >= 16;
        }

        bool sha256 (const std::vector<BYTE>& input, std::vector<BYTE>& digest)
        {
            BCRYPT_ALG_HANDLE alg = nullptr;
            BCRYPT_HASH_HANDLE hash = nullptr;
            DWORD hashBytes = 0, returned = 0;
            if (BCryptOpenAlgorithmProvider (&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return false;
            bool ok = BCryptGetProperty (alg, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&hashBytes), sizeof(hashBytes), &returned, 0) >= 0;
            if (ok) ok = BCryptCreateHash (alg, &hash, nullptr, 0, nullptr, 0, 0) >= 0;
            if (ok) ok = BCryptHashData (hash, const_cast<PUCHAR>(input.data()), (ULONG)input.size(), 0) >= 0;
            digest.resize (hashBytes);
            if (ok) ok = BCryptFinishHash (hash, digest.data(), hashBytes, 0) >= 0;
            if (hash) BCryptDestroyHash (hash);
            BCryptCloseAlgorithmProvider (alg, 0);
            return ok;
        }

        bool hexToBytes (const char* hex, std::vector<BYTE>& bytes)
        {
            const size_t n = std::strlen (hex);
            if (n % 2 != 0) return false;
            bytes.resize (n / 2);
            for (size_t i = 0; i < bytes.size(); ++i)
            {
                unsigned int v = 0;
                if (sscanf_s (hex + i * 2, "%2x", &v) != 1) return false;
                bytes[i] = (BYTE) v;
            }
            return true;
        }

        bool base64Decode (const juce::String& text, std::vector<BYTE>& output)
        {
            DWORD size = 0;
            if (! CryptStringToBinaryA (text.toRawUTF8(), 0, CRYPT_STRING_BASE64, nullptr, &size, nullptr, nullptr)) return false;
            output.resize (size);
            return CryptStringToBinaryA (text.toRawUTF8(), 0, CRYPT_STRING_BASE64, output.data(), &size, nullptr, nullptr) != FALSE;
        }

        bool verifySignedLicense (const juce::String& signedValue, juce::String& error)
        {
            const int dot = signedValue.indexOfChar ('.');
            if (dot <= 0) { error = "Formato de licencia incorrecto."; return false; }
            const auto body = signedValue.substring (0, dot);
            const auto signatureText = signedValue.substring (dot + 1);
            std::vector<BYTE> payloadBytes, signature, modulus;
            if (! base64Decode (body, payloadBytes) || ! base64Decode (signatureText, signature)
                || ! hexToBytes (publicModulusHex, modulus))
            { error = "No se pudo leer la licencia firmada."; return false; }

            BCRYPT_ALG_HANDLE alg = nullptr;
            BCRYPT_KEY_HANDLE key = nullptr;
            if (BCryptOpenAlgorithmProvider (&alg, BCRYPT_RSA_ALGORITHM, nullptr, 0) < 0)
            { error = "No se pudo iniciar la verificación RSA."; return false; }

            std::vector<BYTE> blob (sizeof (BCRYPT_RSAKEY_BLOB) + 3 + modulus.size());
            auto* header = reinterpret_cast<BCRYPT_RSAKEY_BLOB*> (blob.data());
            header->Magic = BCRYPT_RSAPUBLIC_MAGIC;
            header->BitLength = 2048;
            header->cbPublicExp = 3;
            header->cbModulus = (ULONG) modulus.size();
            header->cbPrime1 = 0; header->cbPrime2 = 0;
            BYTE* ptr = blob.data() + sizeof (BCRYPT_RSAKEY_BLOB);
            ptr[0] = 0x01; ptr[1] = 0x00; ptr[2] = 0x01;
            std::copy (modulus.begin(), modulus.end(), ptr + 3);
            bool ok = BCryptImportKeyPair (alg, nullptr, BCRYPT_RSAPUBLIC_BLOB, &key, blob.data(), (ULONG)blob.size(), 0) >= 0;

            std::vector<BYTE> bodyBytes (body.toRawUTF8(), body.toRawUTF8() + body.getNumBytesAsUTF8());
            std::vector<BYTE> digest;
            if (ok) ok = sha256 (bodyBytes, digest);
            BCRYPT_PKCS1_PADDING_INFO padding { BCRYPT_SHA256_ALGORITHM };
            if (ok) ok = BCryptVerifySignature (key, &padding, digest.data(), (ULONG)digest.size(),
                                                signature.data(), (ULONG)signature.size(), BCRYPT_PAD_PKCS1) >= 0;
            if (key) BCryptDestroyKey (key);
            BCryptCloseAlgorithmProvider (alg, 0);
            if (! ok) { error = "La firma RSA de la licencia no es válida."; return false; }

            const auto payloadText = juce::String::fromUTF8 (reinterpret_cast<const char*> (payloadBytes.data()), (int)payloadBytes.size());
            const auto parsed = juce::JSON::parse (payloadText);
            if (! parsed.isObject()) { error = "Contenido de licencia inválido."; return false; }
            auto* payloadObject = parsed.getDynamicObject();
            if (payloadObject == nullptr) { error = "Contenido de licencia inválido."; return false; }
            const auto product = payloadObject->getProperty ("product").toString();
            const auto machineHash = payloadObject->getProperty ("machineHash").toString();
            const auto version = (int) payloadObject->getProperty ("version");
            juce::String machineGuid;
            if (version != 2 || product != productId || ! getMachineGuid (machineGuid))
            { error = "La licencia requiere una renovación online o no corresponde a este producto."; return false; }
            const auto validUntil = payloadObject->getProperty ("validUntil").toString();
            const auto nowIso = juce::Time::getCurrentTime().toISO8601 (true);
            if (validUntil.isEmpty() || validUntil <= nowIso)
            { error = "El período de 7 días venció. Conectate a Internet para renovar la licencia."; return false; }
            const auto hashInput = (productId + ":" + machineGuid).toStdString();
            std::vector<BYTE> input (hashInput.begin(), hashInput.end()), expected;
            if (! sha256 (input, expected)) { error = "No se pudo comprobar el equipo."; return false; }
            juce::String expectedHex;
            for (auto b : expected) expectedHex += juce::String::toHexString ((int)b).paddedLeft ('0', 2).toLowerCase();
            if (! expectedHex.equalsIgnoreCase (machineHash))
            { error = "Esta licencia fue emitida para otra computadora."; return false; }
            return true;
        }

        bool saveProtectedLicense (const juce::String& signedValue)
        {
            DATA_BLOB in {}, out {};
            in.pbData = reinterpret_cast<BYTE*> (const_cast<char*> (signedValue.toRawUTF8()));
            in.cbData = (DWORD) signedValue.getNumBytesAsUTF8();
            if (! CryptProtectData (&in, L"EL MAESTRO SAICHAN license", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) return false;
            auto file = licenseFile();
            const bool ok = file.replaceWithData (out.pbData, out.cbData);
            LocalFree (out.pbData);
            return ok;
        }

        bool readProtectedLicense (juce::String& signedValue)
        {
            auto file = licenseFile();
            if (! file.existsAsFile()) return false;
            juce::MemoryBlock data;
            if (! file.loadFileAsData (data)) return false;
            DATA_BLOB in {}, out {};
            in.pbData = const_cast<BYTE*> (static_cast<const BYTE*> (data.getData()));
            in.cbData = (DWORD) data.getSize();
            if (! CryptUnprotectData (&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) return false;
            signedValue = juce::String::fromUTF8 (reinterpret_cast<const char*> (out.pbData), (int)out.cbData);
            LocalFree (out.pbData);
            return true;
        }

        bool postJson (const juce::String& path, const juce::String& json, juce::String& response, juce::String& error)
        {
            HINTERNET session = WinHttpOpen (L"SaichanLicense/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
            if (! session) { error = "No se pudo iniciar la conexión de Windows."; return false; }
            HINTERNET connection = WinHttpConnect (session, apiHost.toWideCharPointer(), INTERNET_DEFAULT_HTTPS_PORT, 0);
            HINTERNET request = connection ? WinHttpOpenRequest (connection, L"POST", path.toWideCharPointer(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : nullptr;
            bool ok = request != nullptr;
            if (ok)
            {
                DWORD timeout = 12000;
                WinHttpSetTimeouts (request, timeout, timeout, timeout, timeout);
                const wchar_t* headers = L"Content-Type: application/json\r\n";
                const auto payload = json.toStdString();
                const DWORD payloadBytes = static_cast<DWORD> (payload.size());
                ok = WinHttpSendRequest (request, headers, (DWORD)-1L,
                                         payload.empty() ? WINHTTP_NO_REQUEST_DATA : (LPVOID) payload.data(),
                                         payloadBytes, payloadBytes, 0) != FALSE;
                if (ok) ok = WinHttpReceiveResponse (request, nullptr) != FALSE;
                DWORD status = 0, statusSize = sizeof(status);
                if (ok) WinHttpQueryHeaders (request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX);
                std::string result;
                if (ok)
                {
                    DWORD available = 0;
                    while (WinHttpQueryDataAvailable (request, &available) && available > 0)
                    {
                        std::vector<char> chunk (available + 1, 0); DWORD read = 0;
                        if (! WinHttpReadData (request, chunk.data(), available, &read)) { ok = false; break; }
                        result.append (chunk.data(), read);
                    }
                }
                response = juce::String::fromUTF8 (result.c_str());
                if (status < 200 || status >= 300) ok = false;
                if (! ok && error.isEmpty())
                {
                    auto parsed = juce::JSON::parse (response);
                    auto* obj = parsed.getDynamicObject();
                    error = obj != nullptr ? obj->getProperty ("error").toString() : "No se pudo conectar o activar la licencia.";
                }
            }
            else error = "No se pudo abrir la conexión HTTPS.";
            if (request) WinHttpCloseHandle (request);
            if (connection) WinHttpCloseHandle (connection);
            WinHttpCloseHandle (session);
            return ok;
        }
#endif
    }

    bool loadOfflineLicense (juce::String& error)
    {
#if defined(_WIN32)
        juce::String signedValue;
        if (! readProtectedLicense (signedValue)) { licensed.store (false); error = "Ingresá tu número de serie para activar el plugin."; return false; }
        // Las licencias v1 perpetuas se migran obligatoriamente online. Las v2 vigentes
        // permiten abrir offline hasta validUntil y se renuevan al iniciar el plugin.
        const int dot = signedValue.indexOfChar ('.');
        juce::String payloadText;
        if (dot > 0)
        {
            std::vector<BYTE> bytes;
            if (base64Decode (signedValue.substring (0, dot), bytes))
                payloadText = juce::String::fromUTF8 (reinterpret_cast<const char*> (bytes.data()), (int) bytes.size());
        }
        auto parsed = juce::JSON::parse (payloadText);
        auto* obj = parsed.getDynamicObject();
        const int version = obj != nullptr ? (int) obj->getProperty ("version") : 0;
        juce::String machineGuid;
        bool renewed = false;
        bool serverRejected = false;
        if (obj != nullptr && getMachineGuid (machineGuid))
        {
            const auto licenseId = obj->getProperty ("licenseId").toString();
            if (licenseId.isNotEmpty())
            {
                const juce::String requestJson = "{\"licenseId\":\"" + licenseId + "\",\"machineId\":\"" + machineGuid + "\"}";
                juce::String response, netError;
                if (postJson ("/v1/validate", requestJson, response, netError))
                {
                    auto serverReply = juce::JSON::parse (response);
                    auto* reply = serverReply.getDynamicObject();
                    const auto newSigned = reply != nullptr ? reply->getProperty ("signedLicense").toString() : juce::String();
                    juce::String verifyError;
                    if (newSigned.isNotEmpty() && verifySignedLicense (newSigned, verifyError) && saveProtectedLicense (newSigned))
                    { signedValue = newSigned; renewed = true; }
                }
                else if (response.isNotEmpty())
                    serverRejected = true; // respuesta HTTP de rechazo: transferencia/revocación
            }
        }
        juce::String verifyError;
        bool ok = ! serverRejected && verifySignedLicense (signedValue, verifyError);
        if (! ok && version == 1) error = "Esta licencia antigua necesita validarse online. Si fue transferida, ya no está autorizada en esta PC.";
        else if (serverRejected) error = "El servidor rechazó esta PC. La licencia fue transferida o revocada.";
        else if (! ok) error = verifyError;
        licensed.store (ok);
        if (ok) error = renewed ? "Licencia renovada por 7 días." : "Licencia vigente offline.";
        return ok;
#else
        licensed.store (false); error = "La activación está disponible en Windows."; return false;
#endif
    }

    bool activateOnline (const juce::String& serial, juce::String& error)
    {
#if defined(_WIN32)
        juce::String machineGuid;
        if (! getMachineGuid (machineGuid)) { error = "No se pudo obtener el identificador de esta PC."; return false; }
        const juce::String requestJson = "{\"serial\":\"" + serial.toUpperCase().trim() + "\",\"machineId\":\"" + machineGuid + "\"}";
        juce::String response;
        if (! postJson ("/v1/activate", requestJson, response, error)) return false;
        const auto parsed = juce::JSON::parse (response);
        if (! parsed.isObject()) { error = "Respuesta del servidor inválida."; return false; }
        auto* obj = parsed.getDynamicObject();
        const auto signedValue = obj != nullptr ? obj->getProperty ("signedLicense").toString() : juce::String();
        if (signedValue.isEmpty()) { error = "El servidor no devolvió una licencia firmada."; return false; }
        if (! verifySignedLicense (signedValue, error)) return false;
        if (! saveProtectedLicense (signedValue)) { error = "No se pudo guardar la licencia en esta PC."; return false; }
        licensed.store (true);
        error = "Activación exitosa. El plugin ya puede usarse sin Internet.";
        return true;
#else
        error = "La activación está disponible en Windows."; return false;
#endif
    }

    bool isLicensed() noexcept { return licensed.load(); }
    juce::String getStatus() { return licensed.load() ? "LICENCIA ACTIVA" : "SIN ACTIVAR"; }
}
