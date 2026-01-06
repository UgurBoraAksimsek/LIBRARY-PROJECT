from flask import Flask, Response, request
import subprocess
import json
import os

app = Flask(__name__)

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
CLI = os.path.join(ROOT, "library_cli")


def run_cli(args, stdin_json=None):
    try:
        p = subprocess.run(
            [CLI, *args],
            input=(json.dumps(stdin_json) if stdin_json is not None else None),
            capture_output=True,
            text=True,
            cwd=ROOT,
        )
    except FileNotFoundError:
        return {"ok": False, "error": "CLI_NOT_FOUND"}, 500

    out = (p.stdout or "").strip()
    err = (p.stderr or "").strip()

    try:
        data = json.loads(out) if out else {"ok": False, "error": "EMPTY_OUTPUT"}
    except json.JSONDecodeError:
        data = {"ok": False, "error": "NON_JSON_OUTPUT", "stdout": out, "stderr": err}

    status = 200 if p.returncode == 0 else 400
    return data, status


# ---------------- BOOKS ----------------

@app.get("/books")
def list_books():
    data, code = run_cli(["list"])
    return Response(json.dumps(data), mimetype="application/json", status=code)


@app.get("/books/<isbn>")
def get_book(isbn):
    data, _ = run_cli(["search-isbn", isbn])
    status = 200 if data.get("ok") else 404
    return Response(json.dumps(data), mimetype="application/json", status=status)


@app.get("/books/search")
def search_books():
    title = request.args.get("title", "").strip()
    if not title:
        return Response(
            json.dumps({"ok": False, "error": "MISSING_QUERY", "detail": "title"}),
            mimetype="application/json",
            status=400,
        )

    data, code = run_cli(["search-title", title])
    return Response(json.dumps(data), mimetype="application/json", status=code)


@app.post("/books")
def create_book():
    try:
        body = request.get_json(force=True)
    except Exception:
        return Response(
            json.dumps({"ok": False, "error": "INVALID_JSON"}),
            mimetype="application/json",
            status=400,
        )

    required = {"isbn", "title", "author", "year", "tags", "available"}
    missing = [k for k in required if k not in body]
    if missing:
        return Response(
            json.dumps({"ok": False, "error": "MISSING_FIELDS", "missing": missing}),
            mimetype="application/json",
            status=400,
        )

    args = [
        "add",
        str(body["isbn"]),
        str(body["title"]),
        str(body["author"]),
        str(body["year"]),
        str(body["tags"]),
        str(body["available"]),
    ]
    data, _ = run_cli(args)

    if data.get("ok"):
        return Response(json.dumps(data), mimetype="application/json", status=201)

    if data.get("error") == "duplicate_isbn":
        return Response(json.dumps(data), mimetype="application/json", status=409)

    return Response(json.dumps(data), mimetype="application/json", status=400)



@app.delete("/books/<isbn>")
def delete_book(isbn):
    data, _ = run_cli(["delete", isbn])

    if data.get("ok"):
        return Response(json.dumps(data), mimetype="application/json", status=200)

    if data.get("error") == "not_found":
        return Response(json.dumps(data), mimetype="application/json", status=404)

    return Response(json.dumps(data), mimetype="application/json", status=400)


# ---------------- SWAGGER ----------------

@app.get("/openapi.json")
def openapi_json():
    with open("openapi.json", "r") as f:
        return Response(f.read(), mimetype="application/json")


@app.get("/docs")
def docs():
    with open("swagger.html", "r") as f:
        return Response(f.read(), mimetype="text/html")


# ---------------- MAIN ----------------

if __name__ == "__main__":
    app.run(host="127.0.0.1", port=5050, debug=True)
