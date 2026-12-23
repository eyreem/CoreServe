#!/usr/bin/env python3
import os
import sys

# Standard CGI Header
print("Content-type: text/html\r\n\r\n")

print("<html><head><title>CGI Python Test</title></head><body>")
print("<h2>Python CGI Execution Successful!</h2>")

# Check Query String (GET)
query_string = os.environ.get("QUERY_STRING", "")
if query_string:
    print(f"<p><strong>Query String Received:</strong> {query_string}</p>")

# Read from stdin (POST)
content_length = os.environ.get("CONTENT_LENGTH")
if content_length:
    body = sys.stdin.read(int(content_length))
    print(f"<p><strong>POST Body Received:</strong> {body}</p>")

print("<h3>Environment Variables:</h3>")
print("<ul>")
for key, value in os.environ.items():
    print(f"<li><strong>{key}:</strong> {value}</li>")
print(f"<li><strong>Current Working Directory:</strong> {os.getcwd()}</li>")
print("</ul>")

print("</body></html>")

