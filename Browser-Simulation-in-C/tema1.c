/* VODO GERI - 313CC */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PAGES 50
#define LINE_LEN 256

// Represents a web page with ID, URL and description
typedef struct page {
    int id;
    char url[50];
    char *description;
} Page;

// Node for stack implementation
typedef struct stackNode {
    Page *page;
    struct stackNode *next;
} StackNode;

// Stack structure for navigation history
typedef struct stack {
    StackNode *top;
} Stack;

// Browser tab containing current page and navigation stacks
typedef struct tab {
    int id;
    Page *currentPage;
    Stack *backwardStack;  // Stores pages we can go back to
    Stack *forwardStack;   // Stores pages we can go forward to
} Tab;

// Node for doubly-linked list of tabs
typedef struct tabNode {
    Tab *tabData;
    struct tabNode *prev;
    struct tabNode *next;
} TabNode;

// List of all tabs with sentinel node for circular linking
typedef struct {
    TabNode *sentinel;  // Dummy node to simplify list operations
    int count;          // Number of tabs
} TabsList;

// Main browser structure with current tab and list of all tabs
typedef struct browser {
    Tab *current;      // Currently active tab
    TabsList list;     // All open tabs
} Browser;

// Push a page onto a stack
void push(Stack *stack, Page *page) {
    if (!stack || !page) return;
    
    // Create new stack node
    StackNode *node = malloc(sizeof(StackNode));
    if (!node) return;
    
    // Create a copy of the page to store in stack
    node->page = malloc(sizeof(Page));
    if (!node->page) {
        free(node);
        return;
    }
    
    // Copy page data
    node->page->id = page->id;
    strncpy(node->page->url, page->url, sizeof(node->page->url) - 1);
    node->page->url[sizeof(node->page->url) - 1] = '\0';
    node->page->description = strdup(page->description);
    if (!node->page->description) {
        free(node->page);
        free(node);
        return;
    }
    
    // Add to top of stack
    node->next = stack->top;
    stack->top = node;
}

// Pop a page from a stack
Page *pop(Stack *stack) {
    if (!stack || !stack->top) return NULL;

    // Remove top node
    StackNode *topNode = stack->top;
    Page *page = topNode->page;
    stack->top = topNode->next;
    free(topNode);
    return page;
}

// Free all memory used by a stack
void clearStack(Stack *stack) {
    if (!stack) return;
    
    while (stack->top) {
        StackNode *tmp = stack->top;
        stack->top = stack->top->next;
        free(tmp->page->description);
        free(tmp->page);
        free(tmp);
    }
}

// Create a new tab with given ID
Tab *createTab(int id) {
    Tab *tab = malloc(sizeof(Tab));
    if (!tab) return NULL;
    
    tab->id = id;
    
    // Initialize with default page
    tab->currentPage = malloc(sizeof(Page));
    if (!tab->currentPage) {
        free(tab);
        return NULL;
    }
    
    tab->currentPage->id = 0;
    strncpy(tab->currentPage->url, "https://acs.pub.ro/", sizeof(tab->currentPage->url) - 1);
    tab->currentPage->url[sizeof(tab->currentPage->url) - 1] = '\0';
    tab->currentPage->description = strdup("Computer Science");
    if (!tab->currentPage->description) {
        free(tab->currentPage);
        free(tab);
        return NULL;
    }

    // Initialize navigation stacks
    tab->backwardStack = malloc(sizeof(Stack));
    tab->forwardStack = malloc(sizeof(Stack));
    if (!tab->backwardStack || !tab->forwardStack) {
        free(tab->currentPage->description);
        free(tab->currentPage);
        free(tab->backwardStack);
        free(tab->forwardStack);
        free(tab);
        return NULL;
    }

    tab->backwardStack->top = NULL;
    tab->forwardStack->top = NULL;

    return tab;
}

// Free all resources used by a tab
void freeTab(Tab *tab) {
    if (!tab) return;
    
    if (tab->currentPage) {
        free(tab->currentPage->description);
        free(tab->currentPage);
    }
    if (tab->backwardStack) clearStack(tab->backwardStack);
    if (tab->forwardStack) clearStack(tab->forwardStack);
    free(tab->backwardStack);
    free(tab->forwardStack);
    free(tab);
}

// Create a new browser with one default tab
Browser *createBrowser() {
    Browser *browser = malloc(sizeof(Browser));
    if (!browser) return NULL;

    // Initialize sentinel node for tab list
    browser->list.sentinel = malloc(sizeof(TabNode));
    if (!browser->list.sentinel) {
        free(browser);
        return NULL;
    }

    // Set up circular links for empty list
    browser->list.sentinel->next = browser->list.sentinel;
    browser->list.sentinel->prev = browser->list.sentinel;
    browser->list.sentinel->tabData = NULL;
    browser->list.count = 0;

    // Create initial tab with ID 0
    Tab *tab = createTab(0);
    if (!tab) {
        free(browser->list.sentinel);
        free(browser);
        return NULL;
    }

    // Create node for initial tab
    TabNode *node = malloc(sizeof(TabNode));
    if (!node) {
        freeTab(tab);
        free(browser->list.sentinel);
        free(browser);
        return NULL;
    }

    // Add initial tab to list
    node->tabData = tab;
    node->prev = browser->list.sentinel;
    node->next = browser->list.sentinel;
    browser->list.sentinel->next = node;
    browser->list.sentinel->prev = node;
    browser->list.count++;

    browser->current = tab;
    return browser;
}

// Free all browser resources
void freeBrowser(Browser *browser) {
    if (!browser) return;
    
    // Free all tabs in the list
    TabNode *current = browser->list.sentinel->next;
    while (current != browser->list.sentinel) {
        TabNode *next = current->next;
        freeTab(current->tabData);
        free(current);
        current = next;
    }
    
    free(browser->list.sentinel);
    free(browser);
}

// Add a new tab to the browser
void addTab(Browser *browser) {
    if (!browser) return;
    
    static int id_counter = 1;  // Auto-incrementing tab IDs
    
    // Create new tab node
    TabNode *newNode = malloc(sizeof(TabNode));
    if (!newNode) return;
    
    newNode->tabData = createTab(id_counter++);
    if (!newNode->tabData) {
        free(newNode);
        return;
    }

    // Add to end of list (before sentinel)
    TabNode *last = browser->list.sentinel->prev;
    newNode->prev = last;
    newNode->next = browser->list.sentinel;
    last->next = newNode;
    browser->list.sentinel->prev = newNode;
    browser->list.count++;

    // Switch to new tab
    browser->current = newNode->tabData;
}

// Close the current tab
void closeTab(Browser *browser) {
    if (!browser || !browser->current || browser->list.count == 0) {
        printf("403 Forbidden\n");
        return;
    }

    // Can't close the initial tab (id 0)
    if (browser->current->id == 0) {
        printf("403 Forbidden\n");
        return;
    }

    // Find the tab node in the list
    TabNode *node = browser->list.sentinel->next;
    while (node != browser->list.sentinel) {
        if (node->tabData == browser->current) {
            // Determine which tab to switch to after closing
            TabNode *newCurrent = node->prev;
            if (newCurrent == browser->list.sentinel) {
                newCurrent = browser->list.sentinel->next;
            }
            
            // Remove node from list
            node->prev->next = node->next;
            node->next->prev = node->prev;
            browser->list.count--;
            
            // Free resources
            freeTab(node->tabData);
            free(node);
            
            // Switch to new current tab
            browser->current = (newCurrent != browser->list.sentinel) ? 
                newCurrent->tabData : NULL;
            return;
        }
        node = node->next;
    }
}

// Switch to a specific tab by ID
void openTab(Browser *browser, int id) {
    if (!browser) {
        printf("403 Forbidden\n");
        return;
    }

    // Search for tab with matching ID
    TabNode *node = browser->list.sentinel->next;
    while (node != browser->list.sentinel) {
        if (node->tabData && node->tabData->id == id) {
            browser->current = node->tabData;
            return;
        }
        node = node->next;
    }
    printf("403 Forbidden\n");
}

// Switch to next tab in circular list
void switchToNext(Browser *browser) {
    if (!browser || browser->list.count <= 1) return;

    // Find current tab in list
    TabNode *node = browser->list.sentinel->next;
    while (node != browser->list.sentinel) {
        if (node->tabData == browser->current) {
            // Wrap around to first tab if at end
            browser->current = (node->next == browser->list.sentinel) ? 
                browser->list.sentinel->next->tabData : node->next->tabData;
            return;
        }
        node = node->next;
    }
}

// Switch to previous tab in circular list
void switchToPrev(Browser *browser) {
    if (!browser || browser->list.count <= 1) return;

    // Find current tab in list
    TabNode *node = browser->list.sentinel->next;
    while (node != browser->list.sentinel) {
        if (node->tabData == browser->current) {
            // Wrap around to last tab if at beginning
            browser->current = (node->prev == browser->list.sentinel) ? 
                browser->list.sentinel->prev->tabData : node->prev->tabData;
            return;
        }
        node = node->next;
    }
}

// Open a specific page in current tab
void openPage(Browser *browser, int pageId, Page **pages, int count) {
    if (!browser || !browser->current || !pages) {
        printf("403 Forbidden\n");
        return;
    }

    // Find the requested page
    Page *target = NULL;
    for (int i = 0; i < count; i++) {
        if (pages[i] && pages[i]->id == pageId) {
            target = pages[i];
            break;
        }
    }

    if (!target) {
        printf("403 Forbidden\n");
        return;
    }

    // Push current page to backward stack
    if (browser->current->currentPage) {
        push(browser->current->backwardStack, browser->current->currentPage);
    }
    
    // Clear forward stack (new navigation path)
    clearStack(browser->current->forwardStack);

    // Create a copy of the target page
    Page *copy = malloc(sizeof(Page));
    if (!copy) {
        printf("403 Forbidden\n");
        return;
    }
    copy->id = target->id;
    strncpy(copy->url, target->url, sizeof(copy->url) - 1);
    copy->url[sizeof(copy->url) - 1] = '\0';
    copy->description = strdup(target->description);
    if (!copy->description) {
        free(copy);
        printf("403 Forbidden\n");
        return;
    }

    // Replace current page
    if (browser->current->currentPage) {
        free(browser->current->currentPage->description);
        free(browser->current->currentPage);
    }
    browser->current->currentPage = copy;
}

// Navigate backward in current tab
void goBackward(Browser *browser) {
    if (!browser || !browser->current || !browser->current->backwardStack || 
        !browser->current->backwardStack->top) {
        printf("403 Forbidden\n");
        return;
    }

    // Push current page to forward stack
    if (browser->current->currentPage) {
        push(browser->current->forwardStack, browser->current->currentPage);
    }

    // Get previous page from backward stack
    Page *p = pop(browser->current->backwardStack);
    if (!p) {
        printf("403 Forbidden\n");
        return;
    }

    // Replace current page
    if (browser->current->currentPage) {
        free(browser->current->currentPage->description);
        free(browser->current->currentPage);
    }
    browser->current->currentPage = p;
}

// Navigate forward in current tab
void goForward(Browser *browser) {
    if (!browser || !browser->current || !browser->current->forwardStack || 
        !browser->current->forwardStack->top) {
        printf("403 Forbidden\n");
        return;
    }

    // Push current page to backward stack
    if (browser->current->currentPage) {
        push(browser->current->backwardStack, browser->current->currentPage);
    }

    // Get next page from forward stack
    Page *p = pop(browser->current->forwardStack);
    if (!p) {
        printf("403 Forbidden\n");
        return;
    }

    // Replace current page
    if (browser->current->currentPage) {
        free(browser->current->currentPage->description);
        free(browser->current->currentPage);
    }
    browser->current->currentPage = p;
}

// Print all tabs in circular order starting from current
void printTabs(Browser *browser) {
    if (!browser || browser->list.count == 0) {
        printf("403 Forbidden\n");
        return;
    }

    // Find current tab in list
    TabNode *currentNode = browser->list.sentinel->next;
    while (currentNode != browser->list.sentinel) {
        if (currentNode->tabData == browser->current) {
            break;
        }
        currentNode = currentNode->next;
    }

    if (currentNode == browser->list.sentinel) {
        printf("403 Forbidden\n");
        return;
    }

    // Print all tab IDs in circular order starting from current
    TabNode *node = currentNode;
    do {
        printf("%d ", node->tabData->id);
        node = node->next;
        if (node == browser->list.sentinel) {
            node = browser->list.sentinel->next;
        }
    } while (node != currentNode);
    
    // Print current page description
    if (browser->current && browser->current->currentPage) {
        printf("\n%s\n", browser->current->currentPage->description);
    } else {
        printf("\n403 Forbidden\n");
    }
}

// Print navigation history for a specific tab
void printHistory(Browser *browser, int tabId) {
    if (!browser) {
        printf("403 Forbidden\n");
        return;
    }

    // Find the requested tab
    TabNode *node = browser->list.sentinel->next;
    Tab *target = NULL;
    while (node != browser->list.sentinel) {
        if (node->tabData && node->tabData->id == tabId) {
            target = node->tabData;
            break;
        }
        node = node->next;
    }

    if (!target) {
        printf("403 Forbidden\n");
        return;
    }

    // Print forward history (in reverse order)
    Stack tempStack = {NULL};
    StackNode *cursor = target->forwardStack->top;
    while (cursor) {
        push(&tempStack, cursor->page);
        cursor = cursor->next;
    }

    while (tempStack.top) {
        Page *p = pop(&tempStack);
        printf("%s\n", p->url);
        free(p->description);
        free(p);
    }

    // Print current page
    if (target->currentPage) {
        printf("%s\n", target->currentPage->url);
    }

    // Print backward history (in order)
    cursor = target->backwardStack->top;
    while (cursor) {
        printf("%s\n", cursor->page->url);
        cursor = cursor->next;
    }
}

// Load pages from file
Page **loadPages(FILE *f, int *count) {
    if (!f || !count || fscanf(f, "%d\n", count) != 1 || *count <= 0) {
        *count = 0;
        return NULL;
    }

    Page **pages = malloc(sizeof(Page *) * (*count));
    if (!pages) {
        *count = 0;
        return NULL;
    }

    for (int i = 0; i < *count; i++) {
        pages[i] = malloc(sizeof(Page));
        if (!pages[i] || fscanf(f, "%d\n", &pages[i]->id) != 1) {
            for (int j = 0; j < i; j++) {
                free(pages[j]->description);
                free(pages[j]);
            }
            free(pages);
            *count = 0;
            return NULL;
        }

        // Read URL
        if (!fgets(pages[i]->url, sizeof(pages[i]->url), f)) {
            pages[i]->url[0] = '\0';
        }
        pages[i]->url[strcspn(pages[i]->url, "\n")] = 0;

        // Read description
        char buf[LINE_LEN];
        if (!fgets(buf, sizeof(buf), f)) {
            buf[0] = '\0';
        }
        buf[strcspn(buf, "\n")] = 0;
        pages[i]->description = strdup(buf);
        if (!pages[i]->description) {
            for (int j = 0; j <= i; j++) {
                free(pages[j]->description);
                free(pages[j]);
            }
            free(pages);
            *count = 0;
            return NULL;
        }
    }
    return pages;
}

// Free all loaded pages
void freePages(Page **pages, int count) {
    if (!pages) return;
    
    for (int i = 0; i < count; i++) {
        if (pages[i]) {
            free(pages[i]->description);
            free(pages[i]);
        }
    }
    free(pages);
}

int main() {
    FILE *fin = fopen("tema1.in", "r");
    FILE *fout = fopen("tema1.out", "w");
    if (!fin || !fout) {
        fprintf(stderr, "Can't open files.\n");
        return 1;
    }

    stdout = fout;

    // Load pages from input file
    int pageCount;
    Page **pages = loadPages(fin, &pageCount);
    if (!pages && pageCount > 0) {
        fclose(fin);
        fclose(fout);
        return 1;
    }

    // Initialize browser
    Browser *browser = createBrowser();
    if (!browser) {
        freePages(pages, pageCount);
        fclose(fin);
        fclose(fout);
        return 1;
    }

    // Read number of commands
    int N;
    if (fscanf(fin, "%d\n", &N) != 1) {
        freeBrowser(browser);
        freePages(pages, pageCount);
        fclose(fin);
        fclose(fout);
        return 1;
    }

    // Process commands
    char line[LINE_LEN];
    for (int i = 0; i < N; i++) {
        if (!fgets(line, sizeof(line), fin)) {
            break;
        }
        line[strcspn(line, "\n")] = 0;

        if (strcmp(line, "NEW_TAB") == 0) {
            addTab(browser);
        } else if (strcmp(line, "CLOSE") == 0) {
            closeTab(browser);
        } else if (strncmp(line, "OPEN ", 5) == 0) {
            openTab(browser, atoi(line + 5));
        } else if (strcmp(line, "NEXT") == 0) {
            switchToNext(browser);
        } else if (strcmp(line, "PREV") == 0) {
            switchToPrev(browser);
        } else if (strncmp(line, "PAGE ", 5) == 0) {
            openPage(browser, atoi(line + 5), pages, pageCount);
        } else if (strcmp(line, "BACKWARD") == 0) {
            goBackward(browser);
        } else if (strcmp(line, "FORWARD") == 0) {
            goForward(browser);
        } else if (strcmp(line, "PRINT") == 0) {
            printTabs(browser);
        } else if (strncmp(line, "PRINT_HISTORY ", 14) == 0) {
            printHistory(browser, atoi(line + 14));
        }
    }

    // Clean up
    freeBrowser(browser);
    freePages(pages, pageCount);
    fclose(fin);
    fclose(fout);
    return 0;
}