#include <thread>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstring>

struct Word
{
  char * data;
  int count = 1;

  Word ( char * data_ ) :
    data( ::strdup(data_) )
  {}
  
  Word () :
    data(new char[32])
  {}
};

static std::vector<Word*> s_wordsArray;
static Word s_word;
static int s_totalFound =0;


// Worker thread: consume words passed from the main thread and insert them
// in the 'word list' (s_wordsArray), while removing duplicates. Terminate when
// the word 'end' is encountered.
static void workerThread ()
{
  bool endEncountered = false;
  bool found = false;

  while (!endEncountered)
  {
    if (s_word.data[0]) // Do we have a new word?
    {
      // [Change] pass in char* instead of the Word class.
      Word * w = new Word(s_word.data); // Copy the word

      s_word.data[0] = 0; // Inform the producer that we consumed the word

      // [Change] since we set first character of s_word data to 0, need 
      // to use dynamic allocated to confirm end.
      endEncountered = std::strcmp( w->data, "end" ) == 0;

      if (!endEncountered)
      {
        // Do not insert duplicate words
        // [Change] found need to be false until we really find it.
        found = false;
        for ( auto p : s_wordsArray )
        {
          if (!std::strcmp( p->data, w->data ))
          {
            ++p->count;
            found = true;
            break;
          }
        }

        if (!found) {
          s_wordsArray.push_back( w );
        }
      }
    }
  }
};

// Read input words from STDIN and pass them to the worker thread for
// inclusion in the word list.
// Terminate when the word 'end' has been entered.
//
static void readInputWords ()
{
  bool endEncountered = false;
  
  std::thread * worker = new std::thread( workerThread );

  char * linebuf = new char[32];
  
  while (!endEncountered)
  {
    // [Change] std::gets to std::fgets per https://en.cppreference.com/w/cpp/io/c/gets
    if (!std::fgets(linebuf, 32, stdin)) // EOF?
      return;
    // [Change] strip the newline character
    int len = strlen(linebuf);
    if (len > 0 && linebuf[len-1] == '\n') linebuf[len-1] = '\0'; // get rid of newline character

    endEncountered = std::strcmp( linebuf, "end" ) == 0;

    // Pass the word to the worker thread
    std::strcpy( s_word.data, linebuf );
    while (s_word.data[0]); // Wait for the worker thread to consume it
  }

  worker->join(); // Wait for the worker to terminate
}

// Repeatedly ask the user for a word and check whether it was present in the word list
// Terminate on EOF
//
static void lookupWords ()
{
  bool found;
  char * linebuf = new char[32];
    
  for(;;)
  {
    // [Change] found need to be set false until we find it.
    found = false;
    std::printf( "\nEnter a word for lookup:" );
    // [Change] also returns when std::scanf receive ctrl-z.
    int status = std::scanf( "%s", linebuf );
    if (status == EOF || status == 0) { // I don't know how to generate EOF, but ctrl-z with enter 2 times will generate 0.
      return;
    }

    // Initialize the word to search for
    Word * w = new Word();
    std::strcpy( w->data, linebuf );

    // Search for the word
    unsigned i;
    for ( i = 0; i < s_wordsArray.size(); ++i )
    {
      if (std::strcmp( s_wordsArray[i]->data, w->data ) == 0)
      {
        found = true;
        break;
      }
    }

    if (found)
    {
      std::printf( "SUCCESS: '%s' was present %d times in the initial word list\n",
                   s_wordsArray[i]->data, s_wordsArray[i]->count );
      ++s_totalFound;
    }
    else
      std::printf( "'%s' was NOT found in the initial word list\n", w->data );
  }
}

int main ()
{
  try
  {
    readInputWords();
    
    // Sort the words alphabetically
    std::sort( s_wordsArray.begin(), s_wordsArray.end() );

    // Print the word list
    std::printf( "\n=== Word list:\n" );
    for ( auto p : s_wordsArray )
      std::printf( "%s %d\n", p->data, p->count );

    lookupWords();

    printf( "\n=== Total words found: %d\n", s_totalFound );
  }
  catch (std::exception & e)
  {
    std::printf( "error %s\n", e.what() );
  }
  
  return 0;
}