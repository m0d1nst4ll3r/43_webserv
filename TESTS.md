## GET – Successful Tests

### 1. Retrieve an existing HTML file
```bash
curl -i http://localhost:8080/index.html
```
**Expected:** `200 OK` and the HTML page is returned.

### 2. Retrieve a non-existent file
```bash
curl -i http://localhost:8080/inexistant.html
```
**Expected:** `404 Not Found` and the custom 404 error page is returned.

### 3. Retrieve a file with query parameters
```bash
curl -i "http://localhost:8080/index.html?foo=bar"
```
**Expected:** `200 OK`. Query parameters do not affect the filesystem path.

### 4. Directory listing (autoindex)
```bash
curl -i http://localhost:8080/uploads/
```
**Expected:** `200 OK` and an automatically generated HTML directory listing.

### 5. Download a large binary file (10 MB)
```bash
dd if=/dev/urandom of=./www/bigfile.bin bs=1M count=10

curl -v http://localhost:8080/bigfile.bin -o /tmp/bigfile.bin

cmp ./www/bigfile.bin /tmp/bigfile.bin
```
**Expected:** `200 OK`, with a `Content-Length` of `10485760` bytes.

**Result:** Download completed successfully. Binary integrity verified using `cmp` (files are identical).

---

## POST – Successful Tests

### 1. Create a new file
```bash
curl -i -X POST http://localhost:8080/uploads/test.txt --data-binary "First content"
```
**Expected:** `201 Created`

### 2. Replace an existing file
```bash
curl -i -X POST http://localhost:8080/uploads/test.txt --data-binary "Second content"
cat ./www/uploads/test.txt
```
**Expected:** `204 No Content` and the file content is successfully replaced.

### 3. Upload an empty body
```bash
curl -i -X POST http://localhost:8080/uploads/empty.txt --data-binary ""
```
**Expected:** `201 Created`

### 4. Upload special and accented characters
```bash
curl -i -X POST http://localhost:8080/uploads/special.txt \
	--data-binary 'Accents: éàù - Symbols: € @ # & !'

cat ./www/uploads/special.txt
```
**Expected:** `201 Created` and correct file content.

### 5. Upload a binary file (100 KB)
```bash
dd if=/dev/urandom of=/tmp/test.bin bs=1K count=100

curl -i -X POST http://localhost:8080/uploads/test.bin \
	--data-binary @/tmp/test.bin

cmp /tmp/test.bin ./www/uploads/test.bin
```
**Expected:** `201 Created` and identical files (`cmp` produces no output).

### 6. Filename containing encoded spaces
```bash
curl -i -X POST http://localhost:8080/uploads/file%20with%20spaces.txt \
	--data-binary "Test"
```
**Expected:** `201 Created`

### 7. Upload to a non-existent directory
```bash
curl -i -X POST http://localhost:8080/uploads/inexistant/test.txt \
	--data-binary "Hello"
```
**Expected:** `404 Not Found`

### 8. Write permission denied
```bash
chmod 555 ./www/uploads

curl -i -X POST http://localhost:8080/uploads/permission.txt \
	--data-binary "Test"

chmod 755 ./www/uploads
```
**Expected:** `403 Forbidden`

---

## DELETE – Successful Tests

### 1. Delete an existing file
```bash
curl -i -X POST http://localhost:8080/uploads/delete-me.txt \
	--data-binary "To be deleted"

curl -i -X DELETE http://localhost:8080/uploads/delete-me.txt

ls ./www/uploads/delete-me.txt
```
**Expected:** `204 No Content` and the file is deleted.

### 2. Delete an already deleted file
```bash
curl -i -X DELETE http://localhost:8080/uploads/delete-me.txt
```
**Expected:** `404 Not Found`

### 3. Attempt to delete a directory
```bash
curl -i -X DELETE http://localhost:8080/uploads/
```
**Expected:** `403 Forbidden`

### 4. Delete a file in a non-existent directory
```bash
curl -i -X DELETE http://localhost:8080/uploads/inexistant/test.txt
```
**Expected:** `404 Not Found`

### 5. Filename containing encoded spaces
```bash
curl -i -X POST http://localhost:8080/uploads/file%20test.txt \
	--data-binary "Hello"

curl -i -X DELETE http://localhost:8080/uploads/file%20test.txt
```
**Expected:** `201 Created`, followed by `204 No Content`.

### 6. Write permission denied
```bash
echo "Test" > ./www/uploads/permission.txt
chmod 555 ./www/uploads

curl -i -X DELETE http://localhost:8080/uploads/permission.txt

chmod 755 ./www/uploads
```
**Expected:** `403 Forbidden`

---

## Additional Checks

- [x] No leftover temporary files after POST replacements.
- [x] Correct handling of non-existent files.
- [x] Correct handling of permission errors.
- [x] Correct handling of special characters and spaces.
- [x] Binary data integrity verified using `cmp`.
- [x] Successful file deletion verified using `ls`.