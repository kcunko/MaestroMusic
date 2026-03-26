Embedding in your project:

- Create your git project 

- Include Maestro RL template

  git submodule add https://github.com/kcunko/MaestroRLTemplate.git RLTemplate
  cd RLTemplate
  git sparse-checkout init --cone
  git sparse-checkout set RLTemplate
  git config core.sparseCheckout true
  git config core.sparseCheckoutCone false  
  notepad .git/modules/RLTemplate/info/sparse-checkout 
  change "!/*/" into "!/*"