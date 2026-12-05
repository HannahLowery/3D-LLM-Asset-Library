"""Local, encrypted storage for the user's OpenRouter API key (AES-GCM).

The key the user types in Settings is never written to the database or to disk in plain text:

* A random 256-bit AES key (the "master key") is created once and kept in the 
  Keychain (Windows Credential Locker / Secret Service on other systems) through `keyring`.
  If no keychain is available it falls back to a file readable only by this user.
* The API key is encrypted with AES-256-GCM using a fresh 96-bit nonce every time it is
  saved. GCM also authenticates the data, so a tampered file fails to decrypt instead of
  giving back a wrong key.
* Only the nonce + ciphertext are written, to Backend_py/.secrets/api_key.enc (mode 0600).

The plain key only exists in memory, while the agent is calling OpenRouter.
"""

from __future__ import annotations

import base64
import json
import os
import secrets
from pathlib import Path

from cryptography.exceptions import InvalidTag
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

SECRETS_DIR = Path(__file__).resolve().parent / ".secrets"
CIPHERTEXT_FILE = SECRETS_DIR / "api_key.enc"
FALLBACK_MASTER_KEY_FILE = SECRETS_DIR / "master.key"

KEYCHAIN_SERVICE = "AssetLibrary"
KEYCHAIN_ACCOUNT = "api-key-encryption-key"

# Bound into the GCM tag: ciphertext made for anything else will not decrypt as an API key
ASSOCIATED_DATA = b"AssetLibrary/openrouter-api-key/v1"
FORMAT_VERSION = 1
NONCE_BYTES = 12        # 96-bit nonce, the size GCM is designed for
KEY_BYTES = 32          # AES-256


class ApiKeyError(Exception):
    """The stored key is missing, damaged or cannot be decrypted."""


#  Master key

def _write_private(path: Path, data: bytes) -> None:
    """Writes a file only the current user can read (created 0600, replaced atomically)."""
    SECRETS_DIR.mkdir(mode=0o700, exist_ok=True)
    os.chmod(SECRETS_DIR, 0o700)
    temp = path.with_suffix(path.suffix + ".tmp")
    fd = os.open(temp, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    try:
        os.write(fd, data)
        os.fsync(fd)
    finally:
        os.close(fd)
    os.replace(temp, path)


def _keychain():
    try:
        import keyring
        from keyring.backends.fail import Keyring as FailKeyring

        if isinstance(keyring.get_keyring(), FailKeyring):
            return None
        return keyring
    except Exception:  # keyring not installed or no usable backend
        return None


def _master_key() -> bytes:
    """Returns the AES key, creating it the first time."""
    keychain = _keychain()
    if keychain is not None:
        try:
            stored = keychain.get_password(KEYCHAIN_SERVICE, KEYCHAIN_ACCOUNT)
            if stored:
                return base64.b64decode(stored)
            key = AESGCM.generate_key(bit_length=KEY_BYTES * 8)
            keychain.set_password(KEYCHAIN_SERVICE, KEYCHAIN_ACCOUNT, base64.b64encode(key).decode())
            return key
        except Exception:
            pass  # keychain locked or refused: use the private file instead

    if FALLBACK_MASTER_KEY_FILE.exists():
        key = FALLBACK_MASTER_KEY_FILE.read_bytes()
        if len(key) == KEY_BYTES:
            return key
    key = AESGCM.generate_key(bit_length=KEY_BYTES * 8)
    _write_private(FALLBACK_MASTER_KEY_FILE, key)
    return key


#  Encrypt / decrypt

def encrypt(plain_text: str) -> dict:
    nonce = secrets.token_bytes(NONCE_BYTES)
    ciphertext = AESGCM(_master_key()).encrypt(nonce, plain_text.encode("utf-8"), ASSOCIATED_DATA)
    return {
        "version": FORMAT_VERSION,
        "algorithm": "AES-256-GCM",
        "nonce": base64.b64encode(nonce).decode(),
        "ciphertext": base64.b64encode(ciphertext).decode(),   # includes the 16-byte tag
    }


def decrypt(blob: dict) -> str:
    if blob.get("version") != FORMAT_VERSION:
        raise ApiKeyError("Unknown API key file format")
    try:
        nonce = base64.b64decode(blob["nonce"])
        ciphertext = base64.b64decode(blob["ciphertext"])
        return AESGCM(_master_key()).decrypt(nonce, ciphertext, ASSOCIATED_DATA).decode("utf-8")
    except (KeyError, ValueError, InvalidTag) as error:
        raise ApiKeyError("The saved API key could not be decrypted; enter it again in Settings") from error


# The saved API key 

def save_api_key(api_key: str) -> None:
    api_key = api_key.strip()
    if not api_key:
        raise ValueError("The API key is empty")
    _write_private(CIPHERTEXT_FILE, json.dumps(encrypt(api_key)).encode())


def load_api_key() -> str | None:
    """The decrypted key, or None if none was saved."""
    if not CIPHERTEXT_FILE.exists():
        return None
    try:
        blob = json.loads(CIPHERTEXT_FILE.read_text())
    except (OSError, json.JSONDecodeError) as error:
        raise ApiKeyError("The saved API key file is damaged; enter the key again in Settings") from error
    return decrypt(blob)


def delete_api_key() -> None:
    CIPHERTEXT_FILE.unlink(missing_ok=True)


def api_key_status() -> dict:
    """What Settings shows: whether a key is saved, and its last 4 characters."""
    try:
        key = load_api_key()
    except ApiKeyError as error:
        return {"configured": False, "hint": None, "error": str(error)}
    if key is None:
        return {"configured": False, "hint": None, "error": None}
    return {"configured": True, "hint": "…" + key[-4:] if len(key) > 8 else "…", "error": None}
