import os
import sys

# Read the request body.
content_length = int(os.environ.get("CONTENT_LENGTH", "0"))
body = sys.stdin.buffer.read(content_length).decode("utf-8")

# Start the CGI response.
print("Location: /bible.txt")
print()