#include <thread>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <condition_variable>
#include <memory>
#include <string>
#include <iostream>
#include <limits>

struct Word
{
  std::string data;
  int count = 1;

  Word(const std::string& data_) : data(data_)
  {}
  
  Word() = default;
};

static std::vector<std::unique_ptr<Word>> s_wordsArray;
static std::string s_currentWord;
static int s_totalFound = 0;
static bool s_endEncountered = false;
static std::mutex s_mutex;
static std::condition_variable s_cvProducer;
static std::condition_variable s_cvConsumer;


// Worker thread: consume words passed from the main thread and insert them
// in the 'word list' (s_wordsArray), while removing duplicates. Terminate when
// the word 'end' is encountered.
static void workerThread()
{
  while (true)
  {
    std::string word;
    
    // Wait for a word from the producer
    {
      std::unique_lock<std::mutex> lock(s_mutex);
      s_cvConsumer.wait(lock, []{ return !s_currentWord.empty() || s_endEncountered; });
      
      if (s_endEncountered) {
        break;
      }
      
      word = std::move(s_currentWord);
      s_currentWord.clear();
      s_cvProducer.notify_one();
    }
    
    if (word == "end") {
      { 
        std::lock_guard<std::mutex> lock(s_mutex);
        s_endEncountered = true;
      }
      break;
    }
    
    // Do not insert duplicate words
    bool found = false;
    { 
      std::lock_guard<std::mutex> lock(s_mutex);
      for (auto& p : s_wordsArray)
      {
        if (p->data == word)
        {
          ++p->count;
          found = true;
          break;
        }
      }

      if (!found) {
        s_wordsArray.emplace_back(std::make_unique<Word>(word));
      }
    }
  }
}

// Read input words from STDIN and pass them to the worker thread for
// inclusion in the word list.
// Terminate when the word 'end' has been entered.
static void readInputWords()
{
  std::thread worker(workerThread);

  std::string line;
  while (std::getline(std::cin, line))
  {
    if (line == "end") {
      // Pass the end signal to the worker
      { 
        std::unique_lock<std::mutex> lock(s_mutex);
        s_cvConsumer.wait(lock, []{ return s_currentWord.empty(); });
        s_currentWord = std::move(line);
        s_cvConsumer.notify_one();
      }
      break;
    }
    
    // Pass the word to the worker thread
    { 
      std::unique_lock<std::mutex> lock(s_mutex);
      s_cvConsumer.wait(lock, []{ return s_currentWord.empty(); });
      s_currentWord = std::move(line);
      s_cvConsumer.notify_one();
      s_cvProducer.wait(lock, []{ return s_currentWord.empty(); });
    }
  }
  
  // Wait for the worker to process the "end" command
  { 
    std::unique_lock<std::mutex> lock(s_mutex);
    s_cvProducer.wait(lock, []{ return s_currentWord.empty(); });
  }
  
  // Ensure worker thread exits
  { 
    std::unique_lock<std::mutex> lock(s_mutex);
    s_endEncountered = true;
    s_cvConsumer.notify_one();
  }
  
  worker.join(); // Wait for the worker to terminate
}

// Repeatedly ask the user for a word and check whether it was present in the word list
// Terminate on EOF
static void lookupWords()
{
  std::string word;
    
  for(;;)
  {
    std::printf("\nEnter a word for lookup:");
    std::fflush(stdout);
    
    // Clear any remaining newline characters from the input buffer
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    
    if (!std::getline(std::cin, word)) { // Check for EOF or error
      return;
    }
    
    // Skip empty lines
    if (word.empty()) {
      continue;
    }

    // Search for the word
    bool found = false;
    int count = 0;
    std::string foundWord;
    
    { 
      std::lock_guard<std::mutex> lock(s_mutex);
      for (const auto& p : s_wordsArray)
      {
        if (p->data == word)
        {
          found = true;
          count = p->count;
          foundWord = p->data;
          break;
        }
      }
    }

    if (found)
    {
      std::printf("SUCCESS: '%s' was present %d times in the initial word list\n",
                   foundWord.c_str(), count );
      ++s_totalFound;
    }
    else
      std::printf("'%s' was NOT found in the initial word list\n", word.c_str());
  }
}

int main()
{
  try
  {
    readInputWords();
    
    // Sort the words alphabetically
    { 
      std::lock_guard<std::mutex> lock(s_mutex);
      std::sort(s_wordsArray.begin(), s_wordsArray.end(),
                [](const std::unique_ptr<Word>& a, const std::unique_ptr<Word>& b) {
                  return a->data < b->data;
                });
    }

    // Print the word list
    std::printf("\n=== Word list:\n");
    { 
      std::lock_guard<std::mutex> lock(s_mutex);
      for (const auto& p : s_wordsArray)
        std::printf("%s %d\n", p->data.c_str(), p->count);
    }

    lookupWords();

    printf("\n=== Total words found: %d\n", s_totalFound);
  }
  catch (const std::exception& e)
  {
    std::printf("error: %s\n", e.what());
  }
  catch (...)
  {
    std::printf("unknown error\n");
  }
  
  return 0;
}