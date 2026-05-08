****i know there are too many files and to chaotic ,, but trust me the set up is easy 
just in you linux turminal download drogon and make a project (for my case it's guardianangel)
then setup the mysql database to use the server , then just make some good html css file to show the ui
bring your api key form gemini ,, for my case i use gemini pro api key , for your convinience you can too
but if you want to change the api key to other llms just change the api calls to the web in the AnalyzeController.cc code
then just use export LLM_API_KEY="your api key" command followed by sudo -E ./executable_name_in_build_folder -c ../config.json
and remember run these command form the terminal
after this you might be good to go** oh one thing ,,   change the api key with your own api key in the llmclient.h section




there is a thing you may not have all the dependencies downloaded in your system, download them to let the server work properly  
before starting the server do not forget to use cmake.. and make command to make the server (compilaiton)


added some external improvements for better ui and better error and prompt handling 
improvement list ---
1 .in poitn format of the negotiations
2. add a typing animation in chat_box
3. shorten the chat of the bot
4. shorten negotiation tips
5. easy language
6. red linig of critical point 
7. in the place of the white box add a animated legal adive , which will change with time , yello shade transparent and brown border
8. make the analize button and the white space as centered
9. make the arc bigger and drag the top of the chat box as equal to the negotiation tip box





