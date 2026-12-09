# assignment4-os

Mini Shell – Operating Systems Project (C)
Overview
This project is a command-line shell developed in C as part of an Operating Systems course at OSU. The shell provides a basic command-line interface that allows users to execute system commands, manage foreground and background processes, redirect input and output, and interact with operating system processes.

The project explores core operating systems concepts, including process creation, process execution, signal handling, file descriptors, and child-process management.

Features
Command Execution: Parses user input and executes commands using fork() and execvp().
Built-in Commands: Supports cd, status, and exit.
Foreground Processes: Executes commands in the foreground and waits for process completion.
Background Processes: Supports background command execution using & and monitors child processes for completion.
Input Redirection: Redirects standard input from specified files using open() and dup2().
Output Redirection: Redirects standard output to files.
Signal Handling: Implements SIGINT and SIGTSTP handling to manage foreground and background execution behavior.
Foreground-Only Mode: Supports toggling foreground-only execution, temporarily ignoring background execution requests.
Process Monitoring: Uses waitpid() to monitor background processes and report their exit status or termination signals.
Technologies & Concepts
Language: C

