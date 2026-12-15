#!/usr/bin/env python3

import os
import sys
from urllib.parse import parse_qs
from html import escape

# Read the request body.
content_length = int(os.environ.get("CONTENT_LENGTH", "0"))
body = sys.stdin.buffer.read(content_length).decode("utf-8")

# Parse the form data.
form = parse_qs(body, keep_blank_values=True)

# Extract the three fields.
name = form.get("name", [""])[0]
email = form.get("email", [""])[0]
message = form.get("message", [""])[0]

# Start the CGI response.
print("Content-Type: text/html; charset=utf-8")
print()

# Generate the HTML response.
print("<!DOCTYPE html>")
print("<html>")
print("<head>")
print("    <meta charset='utf-8'>")
print("    <title>Form submission</title>")
print("</head>")
print("<body>")
print("    <h1>Form received!</h1>")
print("    <h2>Submitted information:</h2>")
print("    <p><strong>Name:</strong> " + escape(name) + "</p>")
print("    <p><strong>Email:</strong> " + escape(email) + "</p>")
print("    <p><strong>Message:</strong></p>")
print("    <pre>" + escape(message) + "</pre>")
print("    <a href='/'>Go back</a>")
print("</body>")
print("</html>")
