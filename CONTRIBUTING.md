# Contributing to Open Android OS

Thank you for your interest in contributing to Open Android OS! This document provides guidelines for contributing to the project.

## Code of Conduct

We are committed to providing a welcoming and inclusive environment for all contributors. Please read and follow our Code of Conduct.

## Getting Started

1. Fork the repository on GitHub
2. Clone your fork locally
3. Set up the development environment (see [docs/building.md](docs/building.md))
4. Create a feature branch for your changes
5. Make your changes and test them
6. Submit a pull request

## Development Workflow

### Branch Naming

- `feature/description`: New features
- `bugfix/description`: Bug fixes
- `docs/description`: Documentation updates
- `refactor/description`: Code refactoring

### Commit Messages

Use conventional commit format:
```
type(scope): description

Longer description if needed

Fixes #issue-number
```

Types: `feat`, `fix`, `docs`, `style`, `refactor`, `test`, `chore`

### Code Style

- Follow the existing code style in each component
- Use meaningful variable and function names
- Add comments for complex logic
- Include unit tests for new functionality

### Testing

- Write unit tests for new code
- Ensure all tests pass before submitting PR
- Add integration tests for system-level changes
- Test on target hardware when possible

## Areas for Contribution

### High Priority
- Kernel optimizations and security features
- Privacy Manager implementation
- Android compatibility layer
- System performance optimization

### Medium Priority
- UI framework development
- Developer tools and SDK
- Documentation and tutorials
- Test coverage improvements

### Good First Issues
- Bug fixes in existing code
- Documentation improvements
- Unit test additions
- Code cleanup and refactoring

## Submitting Changes

### Pull Request Process

1. Ensure your code follows the project standards
2. Update documentation as needed
3. Add or update tests for your changes
4. Ensure all CI checks pass
5. Request review from maintainers

### Review Criteria

- Code quality and maintainability
- Test coverage and correctness
- Documentation completeness
- Security considerations
- Performance impact

## Community

- GitHub Discussions: General questions and ideas
- GitHub Issues: Bug reports and feature requests
- IRC: #oaos on Libera.Chat
- Matrix: #oaos:matrix.org

## License

By contributing to Open Android OS, you agree that your contributions will be licensed under the GPL v3 license.