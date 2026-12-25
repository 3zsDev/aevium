"""Aevium <-> Python bridge. Reads JSON requests (one per line) on stdin and
writes JSON replies on stdout. Python objects that cannot be sent as plain
JSON stay here and are referenced by id from the Aevium side."""
import importlib
import io
import json
import operator
import sys
import traceback
import os
import site

# `av run` sets this when the program uses the project's environment.
for _p in os.environ.get("AEVIUM_PYTHON_AFTER", "").split(os.pathsep):
    if _p:
        site.addsitedir(_p)

proto = sys.stdout
captured = io.StringIO()
sys.stdout = captured  # print() inside Python code is forwarded with each reply

objects = {}
next_id = 0

PRIMS = (bool, int, float, str, type(None))


def ref(obj):
    global next_id
    next_id += 1
    objects[next_id] = obj
    return {"$ref": next_id}


def encode(v):
    if isinstance(v, PRIMS):
        if isinstance(v, float) and (v != v or v in (float("inf"), float("-inf"))):
            return ref(v)
        return v
    if isinstance(v, (list, tuple)) and len(v) <= 100000:
        return [encode(x) for x in v]
    return ref(v)


def decode(v):
    if isinstance(v, list):
        return [decode(x) for x in v]
    if isinstance(v, dict):
        if "$ref" in v:
            return objects[v["$ref"]]
        if "$f" in v:
            return float(v["$f"])
        if "$dict" in v:
            return {k: decode(x) for k, x in v["$dict"].items()}
    return v


BINOPS = {
    "add": operator.add, "sub": operator.sub, "mul": operator.mul, "truediv": operator.truediv,
    "mod": operator.mod, "pow": operator.pow, "lt": operator.lt, "le": operator.le, "gt": operator.gt, "ge": operator.ge,
    "eq": operator.eq, "ne": operator.ne,
}


def handle(req):
    op = req["op"]
    if op == "import":
        return ref(importlib.import_module(req["name"]))
    obj = objects.get(req.get("ref"))
    if op == "getattr":
        return encode(getattr(obj, req["name"]))
    if op == "setattr":
        setattr(obj, req["name"], decode(req["value"]))
        return None
    if op == "call":
        kwargs = {k: decode(v) for k, v in (req.get("kwargs") or {}).items()}
        return encode(obj(*[decode(a) for a in req["args"]], **kwargs))
    if op == "callattr":  # obj.name(*args, **kwargs) in one round trip
        kwargs = {k: decode(v) for k, v in (req.get("kwargs") or {}).items()}
        return encode(getattr(obj, req["name"])(*[decode(a) for a in req["args"]], **kwargs))
    if op == "getitem":
        return encode(obj[decode(req["key"])])
    if op == "setitem":
        obj[decode(req["key"])] = decode(req["value"])
        return None
    if op == "binop":
        r = BINOPS[req["name"]](decode(req["a"]), decode(req["b"]))
        if isinstance(r, bool) or not hasattr(r, "__bool__") or isinstance(r, PRIMS):
            return encode(r)
        return encode(r)
    if op == "neg":
        return encode(-decode(req["a"]))
    if op == "str":
        return str(obj)
    if op == "repr":
        return repr(obj)
    if op == "float":
        return float(obj)
    if op == "iter":
        return [encode(x) for x in obj]
    if op == "release":
        for i in req["ids"]:
            objects.pop(i, None)
        return None
    raise ValueError("unknown bridge op: " + op)


def main():
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            reply = {"ok": handle(json.loads(line))}
        except BaseException as e:  # noqa: BLE001 - everything is reported back to Aevium
            frames = [f for f in traceback.extract_tb(e.__traceback__) if f.filename != __file__]
            tb = "".join(traceback.format_list(frames)) + "".join(traceback.format_exception_only(type(e), e))
            reply = {"err": {"type": type(e).__name__, "msg": str(e), "tb": tb}}
        out = captured.getvalue()
        if out:
            reply["out"] = out
            captured.seek(0)
            captured.truncate()
        proto.write(json.dumps(reply) + "\n")
        proto.flush()


main()
