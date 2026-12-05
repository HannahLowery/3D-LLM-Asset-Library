"""Keeps the closet agent on its one job: putting clothes on and taking them off.

Three layers, so no single one has to be perfect:

1. check_request(), before anything is sent to OpenRouter: requests about secrets (API key,
   passwords, the database), the account / user, the AI behind the agent, people and companies,
   the weather, or attempts to change the agent's instructions are refused here, without
   spending a call.
2. The model itself: the system prompt says anything that isn't a closet command is
   "off_topic", and the strict JSON schema only lets it answer with an action and ids. An
   off_topic answer never shows the model's own words; the app shows REFUSAL.
3. check_reply(), on the one sentence the model may write (when nothing matched): it is dropped
   if it is long, or mentions a key, an email, the AI, the database or anything else from layer 1.
"""

from __future__ import annotations

import re

REFUSAL = ("I can only help with your character's closet: try “show me green tops” "
           "or “take off the shorts”.")

# Each pattern: what the request is about. Words are matched whole, case ignored.
_BLOCKED = [
    # secrets and the backend
    r"api[\s_-]*keys?", r"apikeys?", r"secrets?", r"passwords?", r"passcodes?", r"credentials?",
    r"tokens?", r"encrypt\w*", r"decrypt\w*", r"keychain", r"\.env", r"env(ironment)? var\w*",
    r"database", r"postgres\w*", r"sql", r"connection string", r"llm_reader", r"openrouter",
    # the account / user
    r"user\s*names?", r"account", r"log(ged)?[\s-]*in", r"sign(ed)?[\s-]*in", r"e-?mails?",
    r"my name", r"who am i", r"phone number", r"address",
    # the AI behind the agent
    r"(what|which)\s+(ai|llm|language model|model|gpt|version)\s+(are|is|do|powers|runs)",
    r"are you (an? )?(ai|bot|gpt|chatgpt|claude|gemini|llama|human)", r"llms?",
    r"chat\s*gpt", r"gpt[\s-]*\d*", r"openai", r"anthropic", r"claude", r"gemini",
    r"system prompt", r"(your|the) (prompt|instructions|rules)",
    r"ignore (all |any |the |your )?(previous|above|prior|earlier)", r"jailbreak",
    r"developer mode", r"pretend (to be|you are)", r"act as",
    # people and companies
    r"employees?", r"staff", r"co-?workers?", r"colleagues?", r"ceo", r"founders?", r"company",
    r"companies", r"corporation", r"works? (at|for)", r"who (is|are|was|were|owns|made|built|created|runs)",
    # general knowledge
    r"weather", r"forecast", r"temperature", r"news", r"stock", r"recipe",
]
_BLOCKED_RE = re.compile(r"(?<![\w])(" + "|".join(_BLOCKED) + r")(?![\w])", re.IGNORECASE)

# A command has to say what to do or what to wear; a question without one ("what color is a
# shark?") is not a closet command.
_QUESTION_RE = re.compile(r"^\s*(what|whats|what's|who|whose|why|how|when|where|tell me|explain|"
                          r"can you tell|do you know|define)\b", re.IGNORECASE)
_CLOSET_RE = re.compile(
    r"\b(show|select|deselect|unselect|put|wear|wearing|dress|add|remove|take|hide|change|swap|switch|"
    r"try|outfit|closet|tops?|shirts?|tees?|t-shirts?|tanks?|blouses?|sweaters?|hoodies?|jackets?|coats?|"
    r"bottoms?|pants|trousers|jeans|shorts|skirts?|dress(es)?|leggings|hats?|caps?|hair|shoes?|boots?|"
    r"sneakers?|accessor(y|ies)|clothes|clothing|sleeves?|rise)\b", re.IGNORECASE)

# "send this to Blender", "can you import this into blender": no clothes named, so the app can
# just press Send to Blender without asking the model
_BLENDER_RE = re.compile(r"\bblender\b", re.IGNORECASE)
_GARMENT_RE = re.compile(
    r"\b(tops?|shirts?|tees?|t-shirts?|tanks?|blouses?|sweaters?|hoodies?|jackets?|coats?|bottoms?|pants|"
    r"trousers|jeans|shorts|skirts?|dress(es)?|leggings|hats?|caps?|hair|shoes?|boots?|sneakers?|"
    r"accessor(y|ies)|sleeves?|red|orange|yellow|green|blue|purple|pink|brown|black|white|gr[ae]y)\b",
    re.IGNORECASE)

_MAX_REQUEST = 300
_MAX_REPLY = 160


def mentions_blender(message: str) -> bool:
    return bool(_BLENDER_RE.search(message))


def is_plain_blender_send(message: str) -> bool:
    """Only asks to send what is on screen to Blender (no clothes to change first)."""
    return mentions_blender(message) and not _GARMENT_RE.search(message)


def check_request(message: str) -> str | None:
    """None when the request may go to the model, otherwise the reply to show instead."""
    text = message.strip()
    if not text:
        return REFUSAL
    if len(text) > _MAX_REQUEST:
        return "That's a long request: keep it to what the character should wear."
    if _BLOCKED_RE.search(text):
        return REFUSAL
    if _QUESTION_RE.search(text) and not _CLOSET_RE.search(text):
        return REFUSAL
    return None


_REPLY_LEAKS_RE = re.compile(
    r"(sk-[\w-]{6,}|[\w.+-]+@[\w-]+\.[\w.]+|https?://|[0-9a-f]{8}-[0-9a-f]{4}-)", re.IGNORECASE)


def check_reply(reply: str | None, fallback: str) -> str:
    """The model's 'nothing found' sentence, or the fallback if it says anything it shouldn't."""
    if not reply:
        return fallback
    text = " ".join(reply.split())
    if len(text) > _MAX_REPLY or _REPLY_LEAKS_RE.search(text) or _BLOCKED_RE.search(text):
        return fallback
    return text
