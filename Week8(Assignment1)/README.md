# LRU Cache Implementation using HashMap and Queue

## About the Project

This project is a Least Recently Used (LRU) Cache built using the C programming language. An LRU cache stores a fixed number of items in memory and removes the item that has not been used for the longest time when the cache becomes full.

The program uses a custom hash table and a doubly linked list queue so that both searching for items and updating their usage order run in O(1) average time.

## Features
* Create a cache with a custom capacity between 1 and 1000.
* Insert new key-value pairs into the cache.
* Update existing keys with new string values and mark them as most recently used.
* Retrieve stored values using integer keys in O(1) average time.
* Automatically evict the least recently used item when the cache reaches full capacity.
* Handle invalid inputs, missing keys, and operations run before cache creation.
* Free all dynamically allocated memory cleanly when creating a new cache or exiting the program.

## Cache Structure
The cache uses the following settings and limits:

| Component | Value |
| --- | --- |
| Minimum Capacity | 1 |
| Maximum Capacity | 1000 |
| Hash Table Buckets | 2003 (prime number for even distribution) |
| Maximum Value Length | 1023 characters |
| Key Type | Integer |
| Value Type | String |

The doubly linked list keeps the Most Recently Used (MRU) item at the front (head) and the Least Recently Used (LRU) item at the rear (tail).

## Commands
| Command | Description |
| --- | --- |
| `createCache <size>` | Initialize a new LRU cache with the given capacity (1 to 1000) |
| `put <key> <data>` | Insert a key-value pair or update an existing key's value |
| `get <key>` | Print the value for the key, or print `NULL` if not found |
| `exit` | Free all allocated memory and close the program |

## How to Compile and Run
Make sure GCC is installed on your system.

1. **Compile the program**
```bash
gcc -Wall -Wextra -Wpedantic lru_cache.c -o lru_cache

```

2. **Run the program**
```bash
./lru_cache

```


## Example Usage
```text
createCache 3
put 101 token_A12
put 102 token_B93
put 103 token_C44
get 101
put 104 token_D11
get 102
get 101
exit

```

**Output:**
```text
token_A12
NULL
token_A12

```

*Note: When `put 104 token_D11` runs on a cache of capacity 3, key `102` is evicted because `101` was just accessed by `get 101`.*

## Implementation Details
* **C Language:** Used to implement the complete cache and command-line interface.
* **Custom Hash Table:** Uses an array of 2003 buckets with separate chaining (`Entry` structs) to map integer keys to queue nodes in O(1) average time.
* **Doubly Linked List Queue:** Built using `Node` structs with dummy `head` and `tail` sentinel nodes to avoid null pointer edge cases when moving or removing nodes.
* **Dynamic Memory Allocation:** Uses `malloc` and `calloc` to create nodes, hash table entries, and dynamic string copies.
* **Input Validation:** Safely skips malformed inputs and prevents buffer overflows using bounded format specifiers.

## Error Handling
The program checks for common errors, such as:

* Running `put` or `get` before calling `createCache` (safely ignored or prints `NULL`).
* Passing a cache capacity outside the valid range of 1 to 1000.
* Looking up a key that does not exist in the cache (prints `NULL`).
* Entering non-numeric values for capacity or keys without crashing or looping infinitely.
* Calling `createCache` multiple times without leaking memory from the previous cache.

## How to Exit
Use the `exit` command to close the program. Before terminating, the program walks through every hash table bucket and linked list node to release all allocated memory.

## Conclusion
This project helped me understand how real-world caching systems maintain fast lookups alongside strict eviction rules. Building both the hash table and the doubly linked list from scratch in C gave me solid practice with pointers, sentinel nodes, collision handling, and leak-free memory management.